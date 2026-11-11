// Loxy: lets the MIUI R rild (mtkfusionrild + libmtk-ril.so) run on AOSP 17
// (LOXY_YAPILACAKLAR_1111.md, item 72; tools/patch/begonia_vendor_shims.py).
//
// mtkfusionrild loads this library in its first DT_NEEDED slot. That does two
// things:
//  1. Our DT_NEEDED libutils.so is queued before libmtkutils.so (MTK's old
//     libutils copy), so String16 / SharedBuffer / RefBase resolve to the AOSP 17
//     libutils. Before, libbinder's static String16 went through the old
//     String16 copy constructor, which wrote to the read-only static buffer.
//  2. Thread::run() below comes before libutils' one. libmtk-ril starts threads
//     that no sp<> owns yet (RfxMclDispatcherThread::init). AOSP 14+ aborts there
//     ("incStrongRequireStrong() called on ... which isn't already owned");
//     Android 13 took the first strong reference. We take a temporary first
//     strong reference around the real run(); the thread then holds itself
//     (mHoldSelf) and is freed when it ends, as on Android 13.
#include <dlfcn.h>

#include <utils/Thread.h>

namespace android {

namespace {

// RefBase.cpp INITIAL_STRONG_VALUE: no strong reference was ever taken.
constexpr int32_t kInitialStrongValue = 1 << 28;

using RunFn = status_t (*)(Thread*, const char*, int32_t, size_t);

RunFn realRun() {
    static RunFn fn =
            reinterpret_cast<RunFn>(dlsym(RTLD_NEXT, "_ZN7android6Thread3runEPKcim"));
    return fn;
}

}  // namespace

status_t Thread::run(const char* name, int32_t priority, size_t stack) {
    RunFn real = realRun();
    if (real == nullptr) {
        return INVALID_OPERATION;
    }
    const RefBase* base = this;
    if (base->getStrongCount() != kInitialStrongValue) {
        return real(this, name, priority, stack);
    }
    base->incStrong(this);
    status_t result = real(this, name, priority, stack);
    base->decStrong(this);
    return result;
}

}  // namespace android
