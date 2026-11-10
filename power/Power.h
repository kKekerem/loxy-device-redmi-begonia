/*
 * Copyright (C) 2026 Loxy OS
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/android/hardware/power/BnPower.h>

#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <string>
#include <thread>

namespace aidl::android::hardware::power::impl::loxy {

/**
 * IPower (V1) for the MT6785: the hints of configs/powerhint.json written straight to the
 * kernel's boost nodes. Overlapping hints are merged per node by priority (launch over
 * interaction over expensive rendering); a hint with a deadline ends on its own.
 */
class Power : public BnPower {
  public:
    Power();
    ~Power() override;

    ndk::ScopedAStatus setMode(Mode type, bool enabled) override;
    ndk::ScopedAStatus isModeSupported(Mode type, bool* _aidl_return) override;
    ndk::ScopedAStatus setBoost(Boost type, int32_t durationMs) override;
    ndk::ScopedAStatus isBoostSupported(Boost type, bool* _aidl_return) override;

  private:
    using Clock = std::chrono::steady_clock;

    /** Turns hint {@code id} on until {@code until} (Clock::time_point::max(): until off). */
    void activate(int id, Clock::time_point until);
    void deactivate(int id);
    /** Writes the merged value of every node (only what changed). Called with mLock held. */
    void applyLocked();
    void timeoutLoop();

    std::mutex mLock;
    std::condition_variable mWake;
    std::map<int, Clock::time_point> mActive;
    std::map<int, std::string> mWritten;
    /** Value of each node without a hint (CPU minimums read from cpuinfo_min_freq). */
    std::map<int, std::string> mIdle;
    bool mStop = false;
    std::thread mTimer;
};

}  // namespace aidl::android::hardware::power::impl::loxy
