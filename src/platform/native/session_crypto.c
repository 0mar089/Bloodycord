/* RSA-OAEP(SHA-256) for the QR sign-in session, over each system's own library: OpenSSL 3 on Linux, CNG on
 * Windows and the Security framework on macOS.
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

#elif defined(_WIN32) || defined(__APPLE__)

/* What comes before a 2048-bit RSAPublicKey in its SubjectPublicKeyInfo. */
static const uint8_t spki_start[24] = {0x30, 0x82, 0x01, 0x22, 0x30, 0x0d, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86,
                                       0xf7, 0x0d, 0x01, 0x01, 0x01, 0x05, 0x00, 0x03, 0x82, 0x01, 0x0f, 0x00};
#define SPKI 294

#ifdef _WIN32

#include <windows.h>
#include <bcrypt.h>
#include <stdlib.h>

void *bloodycord_rsa_new(void) {
    BCRYPT_ALG_HANDLE rsa = NULL;
    BCRYPT_KEY_HANDLE key = NULL;
    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&rsa, BCRYPT_RSA_ALGORITHM, NULL, 0))) return NULL;
    if (BCRYPT_SUCCESS(BCryptGenerateKeyPair(rsa, &key, 2048, 0)) && !BCRYPT_SUCCESS(BCryptFinalizeKeyPair(key, 0))) {
        BCryptDestroyKey(key);
        key = NULL;
    }
    /* The key keeps what it needs of the provider. */
    BCryptCloseAlgorithmProvider(rsa, 0);
    return key;
}

void bloodycord_rsa_free(void *key) { BCryptDestroyKey(key); }

int32_t bloodycord_rsa_spki(void *key, uint8_t *out, size_t cap, uint64_t *written) {
    struct { BCRYPT_RSAKEY_BLOB head; uint8_t rest[512]; } blob;
    ULONG len = 0;
    *written = 0;
    if (cap < SPKI || !BCRYPT_SUCCESS(BCryptExportKey(key, NULL, BCRYPT_RSAPUBLIC_BLOB, (PUCHAR)&blob, sizeof blob, &len, 0))) return -1;
    const uint8_t *exponent = (const uint8_t *)&blob + sizeof blob.head;
    static const uint8_t usual[3] = {1, 0, 1};
    if (blob.head.cbModulus != 256 || blob.head.cbPublicExp != 3 || memcmp(exponent, usual, 3) || !(exponent[3] & 0x80)) return -1;
    static const uint8_t modulus_start[9] = {0x30, 0x82, 0x01, 0x0a, 0x02, 0x82, 0x01, 0x01, 0x00};
    static const uint8_t exponent_whole[5] = {0x02, 0x03, 0x01, 0x00, 0x01};
    memcpy(out, spki_start, 24);
    memcpy(out + 24, modulus_start, 9);
    memcpy(out + 33, exponent + 3, 256);
    memcpy(out + 289, exponent_whole, 5);
    *written = SPKI;
    return 0;
}

int32_t bloodycord_rsa_decrypt(void *key, const uint8_t *in, size_t in_len, uint8_t *out, size_t cap, uint64_t *written) {
    BCRYPT_OAEP_PADDING_INFO padding = {BCRYPT_SHA256_ALGORITHM, NULL, 0};
    ULONG len = 0;
    *written = 0;
    if (!BCRYPT_SUCCESS(BCryptDecrypt(key, (PUCHAR)in, (ULONG)in_len, &padding, NULL, 0, out, (ULONG)cap, &len, BCRYPT_PAD_OAEP))) {
        SecureZeroMemory(out, cap);
        return -1;
    }
    *written = len;
    return 0;
}

int32_t bloodycord_rsa_encrypt(void *key, const uint8_t *in, size_t in_len, uint8_t *out, size_t cap, uint64_t *written) {
    BCRYPT_OAEP_PADDING_INFO padding = {BCRYPT_SHA256_ALGORITHM, NULL, 0};
    ULONG len = 0;
    *written = 0;
    if (!BCRYPT_SUCCESS(BCryptEncrypt(key, (PUCHAR)in, (ULONG)in_len, &padding, NULL, 0, out, (ULONG)cap, &len, BCRYPT_PAD_OAEP))) return -1;
    *written = len;
    return 0;
}

int32_t bloodycord_sha256(const uint8_t *in, size_t in_len, uint8_t *out, size_t cap) {
    BCRYPT_ALG_HANDLE sha = NULL;
    if (cap < 32 || !BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&sha, BCRYPT_SHA256_ALGORITHM, NULL, 0))) return -1;
    BCRYPT_HASH_HANDLE hash = NULL;
    int good = BCRYPT_SUCCESS(BCryptCreateHash(sha, &hash, NULL, 0, NULL, 0, 0)) &&
               BCRYPT_SUCCESS(BCryptHashData(hash, (PUCHAR)in, (ULONG)in_len, 0)) &&
               BCRYPT_SUCCESS(BCryptFinishHash(hash, out, 32, 0));
    if (hash) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(sha, 0);
    return good ? 0 : -1;
}

#else

#include <CommonCrypto/CommonDigest.h>
#include <Security/Security.h>

void *bloodycord_rsa_new(void) {
    int bits = 2048;
    CFNumberRef size = CFNumberCreate(NULL, kCFNumberIntType, &bits);
    const void *names[] = {kSecAttrKeyType, kSecAttrKeySizeInBits};
    const void *values[] = {kSecAttrKeyTypeRSA, size};
    CFDictionaryRef wanted = CFDictionaryCreate(NULL, names, values, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    /* Without being told to keep it, the system keeps the key only in memory. */
    SecKeyRef key = wanted ? SecKeyCreateRandomKey(wanted, NULL) : NULL;
    if (wanted) CFRelease(wanted);
    if (size) CFRelease(size);
    return (void *)key;
}

void bloodycord_rsa_free(void *key) { CFRelease((SecKeyRef)key); }

static int32_t give(CFDataRef data, uint8_t *out, size_t cap, uint64_t *written) {
    *written = 0;
    if (!data) return -1;
    size_t len = (size_t)CFDataGetLength(data);
    if (len <= cap) {
        memcpy(out, CFDataGetBytePtr(data), len);
        *written = len;
    }
    CFRelease(data);
    return len <= cap ? 0 : -1;
}

int32_t bloodycord_rsa_spki(void *key, uint8_t *out, size_t cap, uint64_t *written) {
    *written = 0;
    SecKeyRef open = SecKeyCopyPublicKey((SecKeyRef)key);
    if (!open || cap < SPKI) { if (open) CFRelease(open); return -1; }
    CFDataRef data = SecKeyCopyExternalRepresentation(open, NULL);
    CFRelease(open);
    if (give(data, out + 24, cap - 24, written) != 0 || *written != SPKI - 24) { *written = 0; return -1; }
    memcpy(out, spki_start, 24);
    *written = SPKI;
    return 0;
}

int32_t bloodycord_rsa_decrypt(void *key, const uint8_t *in, size_t in_len, uint8_t *out, size_t cap, uint64_t *written) {
    *written = 0;
    CFDataRef sealed = CFDataCreate(NULL, in, (CFIndex)in_len);
    if (!sealed) return -1;
    CFDataRef plain = SecKeyCreateDecryptedData((SecKeyRef)key, kSecKeyAlgorithmRSAEncryptionOAEPSHA256, sealed, NULL);
    CFRelease(sealed);
    return give(plain, out, cap, written);
}

int32_t bloodycord_rsa_encrypt(void *key, const uint8_t *in, size_t in_len, uint8_t *out, size_t cap, uint64_t *written) {
    *written = 0;
    CFDataRef plain = CFDataCreate(NULL, in, (CFIndex)in_len);
    SecKeyRef open = SecKeyCopyPublicKey((SecKeyRef)key);
    CFDataRef sealed = plain && open ? SecKeyCreateEncryptedData(open, kSecKeyAlgorithmRSAEncryptionOAEPSHA256, plain, NULL) : NULL;
    if (plain) CFRelease(plain);
    if (open) CFRelease(open);
    return give(sealed, out, cap, written);
}

int32_t bloodycord_sha256(const uint8_t *in, size_t in_len, uint8_t *out, size_t cap) {
    if (cap < 32) return -1;
    return CC_SHA256(in, (CC_LONG)in_len, out) ? 0 : -1;
}

#endif

#else /* Nowhere else can it sign in, so every call fails closed. */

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
