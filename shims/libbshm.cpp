// Loxy: libnvram.so / libsysenv.so (MIUI R) import the pre-S overload
// android::base::Basename(const std::string&). AOSP 17 libbase only has
// Basename(std::string_view). The blobs load this library instead of
// libbase.so (DT_NEEDED rewritten); libbase stays in the tree through us.
#include <string>
#include <string_view>

#include <android-base/file.h>

namespace android {
namespace base {

std::string Basename(const std::string& path) {
    return Basename(std::string_view(path));
}

}  // namespace base
}  // namespace android
