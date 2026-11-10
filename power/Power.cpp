/*
 * Copyright (C) 2026 Loxy OS
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "LoxyPowerHAL"

#include "Power.h"

#include <android-base/file.h>
#include <android-base/logging.h>

#include <algorithm>
#include <set>
#include <vector>

namespace aidl::android::hardware::power::impl::loxy {

namespace {

// Nodes and values of configs/powerhint.json; the value of a node without any hint is its idle.
enum NodeId {
    LITTLE_MIN,
    BIG_MIN,
    TA_SCHEDTUNE,
    UCLAMP_MIN,
    FG_UCLAMP_MIN,
    TA_UCLAMP_MIN,
    FG_BOOST,
    DRAM_OPP,
    CCI_MODE,
    FBT_BHR_OPP,
    FBT_BOOST_TA,
    GPU_BLOCK_BOOST,
    GPU_DVFS_INTERVAL,
    GPU_SCHED_MODE,
    NODE_COUNT,
};

struct Node {
    const char* path;
    const char* idle;
};

constexpr Node kNodes[NODE_COUNT] = {
        {"/sys/devices/system/cpu/cpufreq/policy0/scaling_min_freq", "-1"},
        {"/sys/devices/system/cpu/cpufreq/policy6/scaling_min_freq", "-1"},
        {"/dev/stune/top-app/schedtune.boost", "10"},
        {"/proc/perfmgr/boost_ctrl/eas_ctrl/perfserv_uclamp_min", "0"},
        {"/proc/perfmgr/boost_ctrl/eas_ctrl/perfserv_fg_uclamp_min", "0"},
        {"/proc/perfmgr/boost_ctrl/eas_ctrl/perfserv_ta_uclamp_min", "0"},
        {"/proc/perfmgr/boost_ctrl/eas_ctrl/perfserv_fg_boost", "0"},
        {"/proc/perfmgr/boost_ctrl/dram_ctrl/ddr", "-1"},
        {"/proc/cpufreq/cpufreq_cci_mode", "0"},
        {"/sys/module/fbt_cpu/parameters/bhr_opp", "1"},
        {"/sys/kernel/fpsgo/fbt/boost_ta", "0"},
        {"/sys/kernel/fpsgo/common/gpu_block_boost", "0"},
        {"/sys/devices/platform/13040000.mali/dvfs_period", "100"},
        {"/sys/devices/platform/13040000.mali/js_ctx_scheduling_mode", "0"},
};

// Hints by priority: a lower id wins a node over a higher one.
enum HintId { HINT_LAUNCH, HINT_INTERACTION, HINT_EXPENSIVE_RENDERING };

using Hint = std::vector<std::pair<NodeId, const char*>>;

const Hint& hint(int id) {
    static const Hint kLaunch = {
            {FBT_BOOST_TA, "1"},      {BIG_MIN, "2050000"},   {LITTLE_MIN, "2000000"},
            {TA_UCLAMP_MIN, "100"},   {UCLAMP_MIN, "100"},    {GPU_BLOCK_BOOST, "101"},
            {DRAM_OPP, "1"},          {TA_SCHEDTUNE, "40"},
    };
    static const Hint kInteraction = {
            {LITTLE_MIN, "1275000"}, {BIG_MIN, "1419000"},    {TA_SCHEDTUNE, "40"},
            {DRAM_OPP, "0"},         {FBT_BHR_OPP, "15"},     {CCI_MODE, "1"},
            {FG_BOOST, "50"},        {UCLAMP_MIN, "50"},      {FG_UCLAMP_MIN, "50"},
            {TA_UCLAMP_MIN, "50"},
    };
    static const Hint kExpensiveRendering = {
            {GPU_DVFS_INTERVAL, "75"}, {GPU_SCHED_MODE, "1"}, {GPU_BLOCK_BOOST, "50"},
    };
    switch (id) {
        case HINT_LAUNCH:
            return kLaunch;
        case HINT_INTERACTION:
            return kInteraction;
        default:
            return kExpensiveRendering;
    }
}

// Touch boost when the framework gives no duration; app launch boost at most this long.
constexpr std::chrono::milliseconds kInteractionDefault{120};
constexpr std::chrono::milliseconds kLaunchMax{3000};

}  // namespace

Power::Power() {
    for (int n = 0; n < NODE_COUNT; n++) mIdle[n] = kNodes[n].idle;
    // Releasing a CPU minimum must never depend on the kernel accepting "-1": idle is the
    // cluster's own lowest frequency.
    const std::pair<int, const char*> mins[] = {
            {LITTLE_MIN, "/sys/devices/system/cpu/cpufreq/policy0/cpuinfo_min_freq"},
            {BIG_MIN, "/sys/devices/system/cpu/cpufreq/policy6/cpuinfo_min_freq"},
    };
    for (const auto& [node, path] : mins) {
        std::string v;
        if (::android::base::ReadFileToString(path, &v)) {
            v.erase(v.find_last_not_of(" \n") + 1);
            if (!v.empty()) mIdle[node] = v;
        }
    }
    mTimer = std::thread([this] { timeoutLoop(); });
}

Power::~Power() {
    {
        std::lock_guard<std::mutex> l(mLock);
        mStop = true;
    }
    mWake.notify_all();
    mTimer.join();
}

void Power::activate(int id, Clock::time_point until) {
    std::lock_guard<std::mutex> l(mLock);
    auto it = mActive.find(id);
    if (it != mActive.end() && it->second >= until) return;  // already covered
    mActive[id] = until;
    applyLocked();
    mWake.notify_all();
}

void Power::deactivate(int id) {
    std::lock_guard<std::mutex> l(mLock);
    if (mActive.erase(id) == 0) return;
    applyLocked();
}

void Power::applyLocked() {
    std::string value[NODE_COUNT];
    bool set[NODE_COUNT] = {};
    for (const auto& [id, until] : mActive) {  // ascending id: highest priority first
        for (const auto& [node, v] : hint(id)) {
            if (!set[node]) {
                value[node] = v;
                set[node] = true;
            }
        }
    }
    for (int n = 0; n < NODE_COUNT; n++) {
        const std::string v = set[n] ? value[n] : mIdle[n];
        auto it = mWritten.find(n);
        if (it != mWritten.end() && it->second == v) continue;
        if (!::android::base::WriteStringToFile(v, kNodes[n].path)) {
            // Missing on this kernel: remember the value so it is not retried on every touch.
            static std::set<int> warned;
            if (warned.insert(n).second) PLOG(WARNING) << "cannot write " << kNodes[n].path;
        }
        mWritten[n] = v;
    }
}

void Power::timeoutLoop() {
    std::unique_lock<std::mutex> l(mLock);
    while (!mStop) {
        auto next = Clock::time_point::max();
        for (const auto& [id, until] : mActive) next = std::min(next, until);
        if (next == Clock::time_point::max()) {
            mWake.wait(l);
            continue;
        }
        if (mWake.wait_until(l, next) == std::cv_status::timeout) {
            const auto now = Clock::now();
            bool changed = false;
            for (auto it = mActive.begin(); it != mActive.end();) {
                if (it->second <= now) {
                    it = mActive.erase(it);
                    changed = true;
                } else {
                    ++it;
                }
            }
            if (changed) applyLocked();
        }
    }
}

ndk::ScopedAStatus Power::setMode(Mode type, bool enabled) {
    switch (type) {
        case Mode::LAUNCH:
            if (enabled) {
                activate(HINT_LAUNCH, Clock::now() + kLaunchMax);
            } else {
                deactivate(HINT_LAUNCH);
            }
            break;
        case Mode::EXPENSIVE_RENDERING:
            if (enabled) {
                activate(HINT_EXPENSIVE_RENDERING, Clock::time_point::max());
            } else {
                deactivate(HINT_EXPENSIVE_RENDERING);
            }
            break;
        case Mode::INTERACTIVE:
            if (!enabled) {
                // Screen off: no boost may outlive it.
                std::lock_guard<std::mutex> l(mLock);
                mActive.clear();
                applyLocked();
            }
            break;
        default:
            break;
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Power::isModeSupported(Mode type, bool* _aidl_return) {
    *_aidl_return = type == Mode::LAUNCH || type == Mode::EXPENSIVE_RENDERING ||
                    type == Mode::INTERACTIVE;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Power::setBoost(Boost type, int32_t durationMs) {
    if (type == Boost::INTERACTION) {
        const auto d = durationMs > 0 ? std::chrono::milliseconds(durationMs) : kInteractionDefault;
        activate(HINT_INTERACTION, Clock::now() + d);
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Power::isBoostSupported(Boost type, bool* _aidl_return) {
    *_aidl_return = type == Boost::INTERACTION;
    return ndk::ScopedAStatus::ok();
}

}  // namespace aidl::android::hardware::power::impl::loxy
