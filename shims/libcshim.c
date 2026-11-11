// Loxy: MIUI R blobs import BoringSSL symbols AOSP 17 libcrypto no longer
// exports. They load this library instead of libcrypto.so (DT_NEEDED
// rewritten); libcrypto stays in the tree through us.
//   - wpa_supplicant: sk_dup (renamed OPENSSL_sk_dup).
//   - libwvhidl.so (Widevine DRM HAL, 32 + 64 bit): CBS_init (now inline only).
#include <stddef.h>
#include <stdint.h>

struct stack_st;

struct stack_st* OPENSSL_sk_dup(const struct stack_st* sk);

struct stack_st* sk_dup(const struct stack_st* sk) {
    return OPENSSL_sk_dup(sk);
}

// BoringSSL's CBS: a read-only byte view {data, len}.
struct cbs_st {
    const uint8_t* data;
    size_t len;
};

void CBS_init(struct cbs_st* cbs, const uint8_t* data, size_t len) {
    cbs->data = data;
    cbs->len = len;
}
