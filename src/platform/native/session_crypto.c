/* RSA-OAEP(SHA-256) over the system OpenSSL 3 for the QR sign-in session.
 * Keys live only in memory. Temporary secrets are cleansed before release.
 * Every function returns 0 on success (or a handle) and never prints or aborts. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __linux__

#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rsa.h>
#include <openssl/x509.h>

#if OPENSSL_VERSION_NUMBER < 0x30000000L
#error "Bloodycord needs OpenSSL 3.0 or later"
#endif

void *bloodycord_rsa_new(void) {
    EVP_PKEY *key = EVP_RSA_gen(2048);
    ERR_clear_error();
    return key;
}

void bloodycord_rsa_free(void *key) { EVP_PKEY_free((EVP_PKEY *)key); }

int32_t bloodycord_rsa_spki(void *key, uint8_t *out, size_t cap, uint64_t *written) {
    *written = 0;
    int need = i2d_PUBKEY((EVP_PKEY *)key, NULL);
    if (need <= 0 || (size_t)need > cap) {
        ERR_clear_error();
        return -1;
    }
    uint8_t *cursor = out;
    int got = i2d_PUBKEY((EVP_PKEY *)key, &cursor);
    ERR_clear_error();
    if (got != need) return -1;
    *written = (uint64_t)got;
    return 0;
}

int32_t bloodycord_rsa_decrypt(void *key, const uint8_t *in, size_t in_len,
                               uint8_t *out, size_t cap, uint64_t *written) {
    int32_t status = -1;
    size_t len = 0;
    *written = 0;
    EVP_PKEY_CTX *ctx = EVP_PKEY_CTX_new((EVP_PKEY *)key, NULL);
    if (ctx && EVP_PKEY_decrypt_init(ctx) > 0 &&
        EVP_PKEY_CTX_set_rsa_padding(ctx, RSA_PKCS1_OAEP_PADDING) > 0 &&
        EVP_PKEY_CTX_set_rsa_oaep_md(ctx, EVP_sha256()) > 0 &&
        EVP_PKEY_CTX_set_rsa_mgf1_md(ctx, EVP_sha256()) > 0 &&
        EVP_PKEY_decrypt(ctx, NULL, &len, in, in_len) > 0 && len <= cap &&
        EVP_PKEY_decrypt(ctx, out, &len, in, in_len) > 0) {
        *written = (uint64_t)len;
        status = 0;
    } else {
        OPENSSL_cleanse(out, cap);
    }
    EVP_PKEY_CTX_free(ctx);
    ERR_clear_error();
    return status;
}

int32_t bloodycord_sha256(const uint8_t *in, size_t in_len, uint8_t *out, size_t cap) {
    unsigned int len = 0;
    if (cap < 32) return -1;
    int ok = EVP_Digest(in, in_len, out, &len, EVP_sha256(), NULL);
    ERR_clear_error();
    return ok == 1 && len == 32 ? 0 : -1;
}

/* Test support: encrypts with the public half, as Discord does. */
int32_t bloodycord_rsa_encrypt(void *key, const uint8_t *in, size_t in_len,
                               uint8_t *out, size_t cap, uint64_t *written) {
    int32_t status = -1;
    size_t len = cap;
    *written = 0;
    EVP_PKEY_CTX *ctx = EVP_PKEY_CTX_new((EVP_PKEY *)key, NULL);
    if (ctx && EVP_PKEY_encrypt_init(ctx) > 0 &&
        EVP_PKEY_CTX_set_rsa_padding(ctx, RSA_PKCS1_OAEP_PADDING) > 0 &&
        EVP_PKEY_CTX_set_rsa_oaep_md(ctx, EVP_sha256()) > 0 &&
        EVP_PKEY_CTX_set_rsa_mgf1_md(ctx, EVP_sha256()) > 0 &&
        EVP_PKEY_encrypt(ctx, out, &len, in, in_len) > 0) {
        *written = (uint64_t)len;
        status = 0;
    }
    EVP_PKEY_CTX_free(ctx);
    ERR_clear_error();
    return status;
}

#else /* Sign-in is Linux-only for now, so every call fails closed. */

void *bloodycord_rsa_new(void) { return NULL; }
void bloodycord_rsa_free(void *key) { (void)key; }

int32_t bloodycord_rsa_spki(void *key, uint8_t *out, size_t cap, uint64_t *written) {
    (void)key; (void)out; (void)cap;
    *written = 0;
    return -1;
}

int32_t bloodycord_rsa_decrypt(void *key, const uint8_t *in, size_t in_len, uint8_t *out, size_t cap, uint64_t *written) {
    (void)key; (void)in; (void)in_len; (void)out; (void)cap;
    *written = 0;
    return -1;
}

int32_t bloodycord_rsa_encrypt(void *key, const uint8_t *in, size_t in_len, uint8_t *out, size_t cap, uint64_t *written) {
    return bloodycord_rsa_decrypt(key, in, in_len, out, cap, written);
}

int32_t bloodycord_sha256(const uint8_t *in, size_t in_len, uint8_t *out, size_t cap) {
    (void)in; (void)in_len; (void)out; (void)cap;
    return -1;
}

#endif
