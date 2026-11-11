// Loxy: symbols the MIUI R camera / video / audio blobs import that AOSP 17 removed.
// The blobs load this library instead of libutils.so / libui.so / libcutils.so (DT_NEEDED
// rewritten by tools/patch/begonia_vendor_shims2.py); we link all three, so everything else
// still resolves.
// The entry points carry the old mangled names and take `this` as the first argument.
#include <ctype.h>
#include <stdlib.h>

#include <map>
#include <string>

#include <android-base/file.h>
#include <android-base/strings.h>
#include <system/audio.h>
#include <ui/GraphicBufferMapper.h>
#include <ui/Rect.h>
#include <utils/String8.h>

using android::GraphicBufferMapper;
using android::Rect;
using android::String8;

namespace {
// android::PropertyMap before S (KeyedVector<String8, String8>). Callers allocate the object
// with the old size (larger than a pointer); we keep a heap map in its first word.
using Props = std::map<std::string, std::string>;
Props*& props(const void* self) {
    return *static_cast<Props**>(const_cast<void*>(self));
}
}  // namespace

extern "C" {

// ------------------------------------------------------------ PropertyMap (libmtkcam_stdutils)
void _ZN7android11PropertyMapC1Ev(void* self) {
    props(self) = new Props();
}

void _ZN7android11PropertyMapD1Ev(void* self) {
    delete props(self);
    props(self) = nullptr;
}

void _ZN7android11PropertyMap5clearEv(void* self) {
    props(self)->clear();
}

void _ZN7android11PropertyMap11addPropertyERKNS_7String8ES3_(void* self, const String8& key,
                                                            const String8& value) {
    (*props(self))[key.c_str()] = value.c_str();
}

bool _ZNK7android11PropertyMap11hasPropertyERKNS_7String8E(const void* self,
                                                          const String8& key) {
    return props(self)->count(key.c_str()) != 0;
}

bool _ZNK7android11PropertyMap14tryGetPropertyERKNS_7String8ERS1_(const void* self,
                                                                 const String8& key,
                                                                 String8& out) {
    auto it = props(self)->find(key.c_str());
    if (it == props(self)->end()) return false;
    out.setTo(it->second.c_str());
    return true;
}

// The typed getters as old libutils had them: decimal int, float, bool = int != 0; an empty or
// malformed value is "not found" (11 Nov: camerahalserver did not link without them).
bool _ZNK7android11PropertyMap14tryGetPropertyERKNS_7String8ERi(const void* self,
                                                               const String8& key, int32_t& out) {
    auto it = props(self)->find(key.c_str());
    if (it == props(self)->end() || it->second.empty()) return false;
    char* end;
    long value = strtol(it->second.c_str(), &end, 10);
    if (*end != '\0') return false;
    out = static_cast<int32_t>(value);
    return true;
}

bool _ZNK7android11PropertyMap14tryGetPropertyERKNS_7String8ERf(const void* self,
                                                               const String8& key, float& out) {
    auto it = props(self)->find(key.c_str());
    if (it == props(self)->end() || it->second.empty()) return false;
    char* end;
    float value = strtof(it->second.c_str(), &end);
    if (*end != '\0') return false;
    out = value;
    return true;
}

bool _ZNK7android11PropertyMap14tryGetPropertyERKNS_7String8ERb(const void* self,
                                                               const String8& key, bool& out) {
    int32_t value;
    if (!_ZNK7android11PropertyMap14tryGetPropertyERKNS_7String8ERi(self, key, value)) {
        return false;
    }
    out = value != 0;
    return true;
}

// ------------------------------------------------------------ libbase (mtk-neuron NNAPI HAL)
// android::base::WriteStringToFd(const std::string&, borrowed_fd): AOSP 17 takes a string_view.
// The neuron service also hosts IApuwareUtils, which the camera HAL server waits for at start.
bool _ZN7android4base15WriteStringToFdERKNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEENS0_11borrowed_fdE(
        const std::string& content, int fd) {
    return android::base::WriteStringToFd(content, fd);
}

// android::base::Trim(const std::string&): AOSP 17 has only the header template. A class
// return type keeps the C++ calling convention (hidden result pointer) under C linkage.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreturn-type-c-linkage"
std::string _ZN7android4base4TrimERKNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
        const std::string& s) {
    return android::base::Trim(s);
}
#pragma clang diagnostic pop

// ------------------------------------------------------------ String8 (libcam.halsensor)
void _ZN7android7String87toUpperEv(String8* self) {
    std::string s(self->c_str());
    for (char& c : s) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    self->setTo(s.c_str());
}

// ------------------------------------------------------------ GraphicBufferMapper (OMX)
int32_t _ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPvPiS9_(
        GraphicBufferMapper* self, buffer_handle_t handle, uint32_t usage, const Rect& bounds,
        void** vaddr, int32_t* outBytesPerPixel, int32_t* outBytesPerStride) {
    // AOSP 17 no longer reports these; -1 means "unknown", as with gralloc 4.
    if (outBytesPerPixel) *outBytesPerPixel = -1;
    if (outBytesPerStride) *outBytesPerStride = -1;
    return self->lock(handle, usage, bounds, vaddr);
}

int32_t _ZN7android19GraphicBufferMapper6unlockEPK13native_handle(GraphicBufferMapper* self,
                                                                  buffer_handle_t handle) {
    return self->unlock(handle, nullptr);
}

// ------------------------------------------------------------ audio formats (audio.primary)
// TypeConverter<DefaultTraits<audio_format_t>>::Table: { literal, value }, nullptr terminated.
struct LoxyFormatEntry {
    const char* literal;
    audio_format_t value;
};

__attribute__((visibility("default")))
extern const LoxyFormatEntry _ZN7android13TypeConverterINS_13DefaultTraitsI14audio_format_tEEE6mTableE[];
const LoxyFormatEntry _ZN7android13TypeConverterINS_13DefaultTraitsI14audio_format_tEEE6mTableE[] = {
    {"AUDIO_FORMAT_DEFAULT", AUDIO_FORMAT_DEFAULT},
    {"AUDIO_FORMAT_PCM_16_BIT", AUDIO_FORMAT_PCM_16_BIT},
    {"AUDIO_FORMAT_PCM_8_BIT", AUDIO_FORMAT_PCM_8_BIT},
    {"AUDIO_FORMAT_PCM_32_BIT", AUDIO_FORMAT_PCM_32_BIT},
    {"AUDIO_FORMAT_PCM_8_24_BIT", AUDIO_FORMAT_PCM_8_24_BIT},
    {"AUDIO_FORMAT_PCM_FLOAT", AUDIO_FORMAT_PCM_FLOAT},
    {"AUDIO_FORMAT_PCM_24_BIT_PACKED", AUDIO_FORMAT_PCM_24_BIT_PACKED},
    {"AUDIO_FORMAT_MP3", AUDIO_FORMAT_MP3},
    {"AUDIO_FORMAT_AMR_NB", AUDIO_FORMAT_AMR_NB},
    {"AUDIO_FORMAT_AMR_WB", AUDIO_FORMAT_AMR_WB},
    {"AUDIO_FORMAT_AAC", AUDIO_FORMAT_AAC},
    {"AUDIO_FORMAT_AAC_MAIN", AUDIO_FORMAT_AAC_MAIN},
    {"AUDIO_FORMAT_AAC_LC", AUDIO_FORMAT_AAC_LC},
    {"AUDIO_FORMAT_AAC_SSR", AUDIO_FORMAT_AAC_SSR},
    {"AUDIO_FORMAT_AAC_LTP", AUDIO_FORMAT_AAC_LTP},
    {"AUDIO_FORMAT_AAC_HE_V1", AUDIO_FORMAT_AAC_HE_V1},
    {"AUDIO_FORMAT_AAC_SCALABLE", AUDIO_FORMAT_AAC_SCALABLE},
    {"AUDIO_FORMAT_AAC_ERLC", AUDIO_FORMAT_AAC_ERLC},
    {"AUDIO_FORMAT_AAC_LD", AUDIO_FORMAT_AAC_LD},
    {"AUDIO_FORMAT_AAC_HE_V2", AUDIO_FORMAT_AAC_HE_V2},
    {"AUDIO_FORMAT_AAC_ELD", AUDIO_FORMAT_AAC_ELD},
    {"AUDIO_FORMAT_AAC_XHE", AUDIO_FORMAT_AAC_XHE},
    {"AUDIO_FORMAT_HE_AAC_V1", AUDIO_FORMAT_HE_AAC_V1},
    {"AUDIO_FORMAT_HE_AAC_V2", AUDIO_FORMAT_HE_AAC_V2},
    {"AUDIO_FORMAT_VORBIS", AUDIO_FORMAT_VORBIS},
    {"AUDIO_FORMAT_OPUS", AUDIO_FORMAT_OPUS},
    {"AUDIO_FORMAT_OPUS_HI_RES", AUDIO_FORMAT_OPUS_HI_RES},
    {"AUDIO_FORMAT_AC3", AUDIO_FORMAT_AC3},
    {"AUDIO_FORMAT_E_AC3", AUDIO_FORMAT_E_AC3},
    {"AUDIO_FORMAT_E_AC3_JOC", AUDIO_FORMAT_E_AC3_JOC},
    {"AUDIO_FORMAT_DTS", AUDIO_FORMAT_DTS},
    {"AUDIO_FORMAT_DTS_HD", AUDIO_FORMAT_DTS_HD},
    {"AUDIO_FORMAT_IEC61937", AUDIO_FORMAT_IEC61937},
    {"AUDIO_FORMAT_DOLBY_TRUEHD", AUDIO_FORMAT_DOLBY_TRUEHD},
    {"AUDIO_FORMAT_EVRC", AUDIO_FORMAT_EVRC},
    {"AUDIO_FORMAT_EVRCB", AUDIO_FORMAT_EVRCB},
    {"AUDIO_FORMAT_EVRCWB", AUDIO_FORMAT_EVRCWB},
    {"AUDIO_FORMAT_EVRCNW", AUDIO_FORMAT_EVRCNW},
    {"AUDIO_FORMAT_AAC_ADIF", AUDIO_FORMAT_AAC_ADIF},
    {"AUDIO_FORMAT_WMA", AUDIO_FORMAT_WMA},
    {"AUDIO_FORMAT_WMA_PRO", AUDIO_FORMAT_WMA_PRO},
    {"AUDIO_FORMAT_AMR_WB_PLUS", AUDIO_FORMAT_AMR_WB_PLUS},
    {"AUDIO_FORMAT_MP2", AUDIO_FORMAT_MP2},
    {"AUDIO_FORMAT_QCELP", AUDIO_FORMAT_QCELP},
    {"AUDIO_FORMAT_DSD", AUDIO_FORMAT_DSD},
    {"AUDIO_FORMAT_FLAC", AUDIO_FORMAT_FLAC},
    {"AUDIO_FORMAT_ALAC", AUDIO_FORMAT_ALAC},
    {"AUDIO_FORMAT_APE", AUDIO_FORMAT_APE},
    {"AUDIO_FORMAT_AAC_ADTS", AUDIO_FORMAT_AAC_ADTS},
    {"AUDIO_FORMAT_AAC_ADTS_MAIN", AUDIO_FORMAT_AAC_ADTS_MAIN},
    {"AUDIO_FORMAT_AAC_ADTS_LC", AUDIO_FORMAT_AAC_ADTS_LC},
    {"AUDIO_FORMAT_AAC_ADTS_SSR", AUDIO_FORMAT_AAC_ADTS_SSR},
    {"AUDIO_FORMAT_AAC_ADTS_LTP", AUDIO_FORMAT_AAC_ADTS_LTP},
    {"AUDIO_FORMAT_AAC_ADTS_HE_V1", AUDIO_FORMAT_AAC_ADTS_HE_V1},
    {"AUDIO_FORMAT_AAC_ADTS_SCALABLE", AUDIO_FORMAT_AAC_ADTS_SCALABLE},
    {"AUDIO_FORMAT_AAC_ADTS_ERLC", AUDIO_FORMAT_AAC_ADTS_ERLC},
    {"AUDIO_FORMAT_AAC_ADTS_LD", AUDIO_FORMAT_AAC_ADTS_LD},
    {"AUDIO_FORMAT_AAC_ADTS_HE_V2", AUDIO_FORMAT_AAC_ADTS_HE_V2},
    {"AUDIO_FORMAT_AAC_ADTS_ELD", AUDIO_FORMAT_AAC_ADTS_ELD},
    {"AUDIO_FORMAT_AAC_ADTS_XHE", AUDIO_FORMAT_AAC_ADTS_XHE},
    {"AUDIO_FORMAT_SBC", AUDIO_FORMAT_SBC},
    {"AUDIO_FORMAT_APTX", AUDIO_FORMAT_APTX},
    {"AUDIO_FORMAT_APTX_HD", AUDIO_FORMAT_APTX_HD},
    {"AUDIO_FORMAT_AC4", AUDIO_FORMAT_AC4},
    {"AUDIO_FORMAT_AC4_L4", AUDIO_FORMAT_AC4_L4},
    {"AUDIO_FORMAT_LDAC", AUDIO_FORMAT_LDAC},
    {"AUDIO_FORMAT_MAT", AUDIO_FORMAT_MAT},
    {"AUDIO_FORMAT_MAT_1_0", AUDIO_FORMAT_MAT_1_0},
    {"AUDIO_FORMAT_MAT_2_0", AUDIO_FORMAT_MAT_2_0},
    {"AUDIO_FORMAT_MAT_2_1", AUDIO_FORMAT_MAT_2_1},
    {"AUDIO_FORMAT_AAC_LATM", AUDIO_FORMAT_AAC_LATM},
    {"AUDIO_FORMAT_AAC_LATM_LC", AUDIO_FORMAT_AAC_LATM_LC},
    {"AUDIO_FORMAT_AAC_LATM_HE_V1", AUDIO_FORMAT_AAC_LATM_HE_V1},
    {"AUDIO_FORMAT_AAC_LATM_HE_V2", AUDIO_FORMAT_AAC_LATM_HE_V2},
    {"AUDIO_FORMAT_CELT", AUDIO_FORMAT_CELT},
    {"AUDIO_FORMAT_APTX_ADAPTIVE", AUDIO_FORMAT_APTX_ADAPTIVE},
    {"AUDIO_FORMAT_LHDC", AUDIO_FORMAT_LHDC},
    {"AUDIO_FORMAT_LHDC_LL", AUDIO_FORMAT_LHDC_LL},
    {"AUDIO_FORMAT_APTX_TWSP", AUDIO_FORMAT_APTX_TWSP},
    {"AUDIO_FORMAT_LC3", AUDIO_FORMAT_LC3},
    {"AUDIO_FORMAT_MPEGH", AUDIO_FORMAT_MPEGH},
    {"AUDIO_FORMAT_MPEGH_BL_L3", AUDIO_FORMAT_MPEGH_BL_L3},
    {"AUDIO_FORMAT_MPEGH_BL_L4", AUDIO_FORMAT_MPEGH_BL_L4},
    {"AUDIO_FORMAT_MPEGH_LC_L3", AUDIO_FORMAT_MPEGH_LC_L3},
    {"AUDIO_FORMAT_MPEGH_LC_L4", AUDIO_FORMAT_MPEGH_LC_L4},
    {"AUDIO_FORMAT_IEC60958", AUDIO_FORMAT_IEC60958},
    {"AUDIO_FORMAT_DTS_UHD", AUDIO_FORMAT_DTS_UHD},
    {"AUDIO_FORMAT_DRA", AUDIO_FORMAT_DRA},
    {"AUDIO_FORMAT_APTX_ADAPTIVE_QLEA", AUDIO_FORMAT_APTX_ADAPTIVE_QLEA},
    {"AUDIO_FORMAT_APTX_ADAPTIVE_R4", AUDIO_FORMAT_APTX_ADAPTIVE_R4},
    {"AUDIO_FORMAT_DTS_HD_MA", AUDIO_FORMAT_DTS_HD_MA},
    {"AUDIO_FORMAT_DTS_UHD_P2", AUDIO_FORMAT_DTS_UHD_P2},
    {"AUDIO_FORMAT_IAMF_SIMPLE_OPUS", AUDIO_FORMAT_IAMF_SIMPLE_OPUS},
    {"AUDIO_FORMAT_IAMF_SIMPLE_AAC", AUDIO_FORMAT_IAMF_SIMPLE_AAC},
    {"AUDIO_FORMAT_IAMF_SIMPLE_PCM", AUDIO_FORMAT_IAMF_SIMPLE_PCM},
    {"AUDIO_FORMAT_IAMF_SIMPLE_FLAC", AUDIO_FORMAT_IAMF_SIMPLE_FLAC},
    {"AUDIO_FORMAT_IAMF_BASE_OPUS", AUDIO_FORMAT_IAMF_BASE_OPUS},
    {"AUDIO_FORMAT_IAMF_BASE_AAC", AUDIO_FORMAT_IAMF_BASE_AAC},
    {"AUDIO_FORMAT_IAMF_BASE_PCM", AUDIO_FORMAT_IAMF_BASE_PCM},
    {"AUDIO_FORMAT_IAMF_BASE_FLAC", AUDIO_FORMAT_IAMF_BASE_FLAC},
    {"AUDIO_FORMAT_IAMF_BASE_ENHANCED_OPUS", AUDIO_FORMAT_IAMF_BASE_ENHANCED_OPUS},
    {"AUDIO_FORMAT_IAMF_BASE_ENHANCED_AAC", AUDIO_FORMAT_IAMF_BASE_ENHANCED_AAC},
    {"AUDIO_FORMAT_IAMF_BASE_ENHANCED_PCM", AUDIO_FORMAT_IAMF_BASE_ENHANCED_PCM},
    {"AUDIO_FORMAT_IAMF_BASE_ENHANCED_FLAC", AUDIO_FORMAT_IAMF_BASE_ENHANCED_FLAC},
    {"AUDIO_FORMAT_APTX_ADAPTIVE_PLUS", AUDIO_FORMAT_APTX_ADAPTIVE_PLUS},
    {nullptr, AUDIO_FORMAT_DEFAULT},
};

}  // extern "C"
