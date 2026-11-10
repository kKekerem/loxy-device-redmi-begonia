// Loxy: the MIUI R wpa_supplicant imports sk_dup; BoringSSL on AOSP 17 only
// exports OPENSSL_sk_dup. wpa_supplicant loads this library instead of
// libcrypto.so (DT_NEEDED rewritten); libcrypto stays in the tree through us.
struct stack_st;

struct stack_st* OPENSSL_sk_dup(const struct stack_st* sk);

struct stack_st* sk_dup(const struct stack_st* sk) {
    return OPENSSL_sk_dup(sk);
}
