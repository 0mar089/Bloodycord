/* Opus and Discord's transport encryption for calls, over libopus, libsodium and, on Linux, OpenSSL 3.
 *
 * No cipher or codec is written here: this file only calls the libraries. Keys and the packet counter
 * stay in native memory and are cleansed on release. Every function returns a length or 0 on success,
 * a negative number on failure, and never prints. */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define SEAL_TAG 16
#define SEAL_COUNTER 4
#define MODE_AES 1
#define MODE_XCHACHA 2

#if defined(__linux__) || defined(_WIN32) || defined(__APPLE__)

#include <opus/opus.h>
#include <sodium.h>

#ifdef __linux__
#include <openssl/err.h>
#include <openssl/evp.h>

typedef EVP_CIPHER_CTX *aes_t;

static int aes_start(aes_t *aes, const uint8_t key[32]) { (void)key; *aes = EVP_CIPHER_CTX_new(); return *aes != NULL; }
static void aes_end(aes_t *aes) { EVP_CIPHER_CTX_free(*aes); }

static int aes_seal(aes_t *aes, const uint8_t *key, const uint8_t *nonce, const uint8_t *in, size_t len, size_t clear, uint8_t *out, uint8_t *tag) {
    int n = 0, tail = 0;
    int good = EVP_EncryptInit_ex(*aes, EVP_aes_256_gcm(), NULL, key, nonce) > 0 &&
               EVP_EncryptUpdate(*aes, NULL, &n, in, (int)clear) > 0 &&
               EVP_EncryptUpdate(*aes, out, &n, in + clear, (int)(len - clear)) > 0 &&
               EVP_EncryptFinal_ex(*aes, out + n, &tail) > 0 &&
               EVP_CIPHER_CTX_ctrl(*aes, EVP_CTRL_GCM_GET_TAG, SEAL_TAG, tag) > 0;
    ERR_clear_error();
    return good;
}

static int aes_open(aes_t *aes, const uint8_t *key, const uint8_t *nonce, const uint8_t *in, size_t len, size_t clear, uint8_t *out, const uint8_t *tag) {
    int n = 0, tail = 0;
    uint8_t copy[SEAL_TAG];
    memcpy(copy, tag, SEAL_TAG);
    int good = EVP_DecryptInit_ex(*aes, EVP_aes_256_gcm(), NULL, key, nonce) > 0 &&
               EVP_DecryptUpdate(*aes, NULL, &n, in, (int)clear) > 0 &&
               EVP_DecryptUpdate(*aes, out, &n, in + clear, (int)(len - clear)) > 0 &&
               EVP_CIPHER_CTX_ctrl(*aes, EVP_CTRL_GCM_SET_TAG, SEAL_TAG, copy) > 0 &&
               EVP_DecryptFinal_ex(*aes, out + n, &tail) > 0;
    ERR_clear_error();
    return good;
}
#else
/* libsodium's AES needs a processor with instructions for it. Without them the other mode is used, which every
 * voice server has. */
typedef crypto_aead_aes256gcm_state *aes_t;

static int aes_start(aes_t *aes, const uint8_t key[32]) {
    *aes = NULL;
    if (!crypto_aead_aes256gcm_is_available()) return 1;
#ifdef _WIN32
    *aes = _aligned_malloc(sizeof **aes, 64);
#else
    if (posix_memalign((void **)aes, 64, sizeof **aes)) *aes = NULL;
#endif
    return *aes && crypto_aead_aes256gcm_beforenm(*aes, key) == 0;
}

static void aes_end(aes_t *aes) {
    if (!*aes) return;
    sodium_memzero(*aes, sizeof **aes);
#ifdef _WIN32
    _aligned_free(*aes);
#else
    free(*aes);
#endif
}

static int aes_seal(aes_t *aes, const uint8_t *key, const uint8_t *nonce, const uint8_t *in, size_t len, size_t clear, uint8_t *out, uint8_t *tag) {
    (void)key;
    return *aes && crypto_aead_aes256gcm_encrypt_detached_afternm(out, tag, NULL, in + clear, len - clear, in, clear, NULL, nonce, *aes) == 0;
}

static int aes_open(aes_t *aes, const uint8_t *key, const uint8_t *nonce, const uint8_t *in, size_t len, size_t clear, uint8_t *out, const uint8_t *tag) {
    (void)key;
    return *aes && crypto_aead_aes256gcm_decrypt_detached_afternm(out, NULL, in + clear, len - clear, tag, in, clear, nonce, *aes) == 0;
}
#endif

void *bloodycord_opus_encoder(int32_t bitrate) {
    int error = OPUS_OK;
    OpusEncoder *encoder = opus_encoder_create(48000, 2, OPUS_APPLICATION_VOIP, &error);
    if (error != OPUS_OK) return NULL;
    /* Error correction lets the others rebuild a lost packet from the one after it. Opus only adds it to speech,
     * and a microphone has one channel, whose whole quality fits in half the size. */
    if (opus_encoder_ctl(encoder, OPUS_SET_BITRATE(bitrate)) != OPUS_OK ||
        opus_encoder_ctl(encoder, OPUS_SET_INBAND_FEC(1)) != OPUS_OK ||
        opus_encoder_ctl(encoder, OPUS_SET_PACKET_LOSS_PERC(10)) != OPUS_OK ||
        opus_encoder_ctl(encoder, OPUS_SET_FORCE_CHANNELS(1)) != OPUS_OK) {
        opus_encoder_destroy(encoder);
        return NULL;
    }
    return encoder;
}

void bloodycord_opus_encoder_free(void *encoder) { opus_encoder_destroy(encoder); }

int32_t bloodycord_opus_encode(void *encoder, const int16_t *pcm, size_t samples, uint8_t *out, size_t cap) {
    return opus_encode(encoder, pcm, (int)(samples / 2), out, (opus_int32)cap);
}

void *bloodycord_opus_decoder(void) {
    int error = OPUS_OK;
    OpusDecoder *decoder = opus_decoder_create(48000, 2, &error);
    return error == OPUS_OK ? decoder : NULL;
}

void bloodycord_opus_decoder_free(void *decoder) { opus_decoder_destroy(decoder); }

/* `fec` rebuilds the packet before this one. An empty packet conceals one frame of `cap` samples. */
int32_t bloodycord_opus_decode(void *decoder, const uint8_t *in, size_t len, int16_t *pcm, size_t cap, int32_t fec) {
    return opus_decode(decoder, len ? in : NULL, (opus_int32)len, pcm, (int)(cap / 2), fec);
}

struct seal {
    int mode;
    uint32_t counter;
    uint8_t key[32];
    aes_t aes;
};

/* Whether this computer can use the faster mode. */
int32_t bloodycord_seal_fast(void) {
#ifdef __linux__
    return 1;
#else
    return sodium_init() >= 0 && crypto_aead_aes256gcm_is_available();
#endif
}

void *bloodycord_seal_new(int32_t mode, const uint8_t *key, size_t len) {
    if (len != 32 || (mode != MODE_AES && mode != MODE_XCHACHA) || sodium_init() < 0) return NULL;
    struct seal *seal = calloc(1, sizeof *seal);
    if (!seal) return NULL;
    seal->mode = mode;
    memcpy(seal->key, key, 32);
    randombytes_buf(&seal->counter, sizeof seal->counter);
    if (!aes_start(&seal->aes, key) || (mode == MODE_AES && !seal->aes)) {
        aes_end(&seal->aes);
        sodium_memzero(seal, sizeof *seal);
        free(seal);
        return NULL;
    }
    return seal;
}

void bloodycord_seal_free(void *handle) {
    struct seal *seal = handle;
    aes_end(&seal->aes);
    sodium_memzero(seal, sizeof *seal);
    free(seal);
}

static void put_counter(uint8_t out[4], uint32_t counter) {
    out[0] = (uint8_t)(counter >> 24);
    out[1] = (uint8_t)(counter >> 16);
    out[2] = (uint8_t)(counter >> 8);
    out[3] = (uint8_t)counter;
}

/* Copies `in` to `out` with everything after `clear` bytes encrypted, then the tag and the counter. */
int32_t bloodycord_seal_packet(void *handle, const uint8_t *in, size_t len, size_t clear, uint8_t *out, size_t cap) {
    struct seal *seal = handle;
    if (clear > len || cap < len + SEAL_TAG + SEAL_COUNTER) return -1;
    uint8_t nonce[24] = {0};
    put_counter(nonce, seal->counter++);
    memcpy(out, in, clear);
    if (seal->mode == MODE_AES) {
        if (!aes_seal(&seal->aes, seal->key, nonce, in, len, clear, out + clear, out + len)) return -1;
    } else if (crypto_aead_xchacha20poly1305_ietf_encrypt_detached(out + clear, out + len, NULL, in + clear, len - clear,
                                                                   in, clear, NULL, nonce, seal->key) != 0) {
        return -1;
    }
    memcpy(out + len + SEAL_TAG, nonce, SEAL_COUNTER);
    return (int32_t)(len + SEAL_TAG + SEAL_COUNTER);
}

/* The other way. Nothing is written to `out` as valid unless the tag matches. */
int32_t bloodycord_seal_open(void *handle, const uint8_t *in, size_t len, size_t clear, uint8_t *out, size_t cap) {
    struct seal *seal = handle;
    if (len < clear + SEAL_TAG + SEAL_COUNTER) return -1;
    size_t plain = len - SEAL_TAG - SEAL_COUNTER;
    if (cap < plain) return -1;
    uint8_t nonce[24] = {0};
    memcpy(nonce, in + plain + SEAL_TAG, SEAL_COUNTER);
    memcpy(out, in, clear);
    if (seal->mode == MODE_AES) {
        if (!aes_open(&seal->aes, seal->key, nonce, in, plain, clear, out + clear, in + plain)) {
            sodium_memzero(out, plain);
            return -1;
        }
    } else if (crypto_aead_xchacha20poly1305_ietf_decrypt_detached(out + clear, NULL, in + clear, plain - clear, in + plain,
                                                                   in, clear, nonce, seal->key) != 0) {
        return -1;
    }
    return (int32_t)plain;
}

#else

void *bloodycord_opus_encoder(int32_t bitrate) { (void)bitrate; return NULL; }
void bloodycord_opus_encoder_free(void *encoder) { (void)encoder; }
int32_t bloodycord_opus_encode(void *e, const int16_t *pcm, size_t n, uint8_t *out, size_t cap) { (void)e; (void)pcm; (void)n; (void)out; (void)cap; return -1; }
void *bloodycord_opus_decoder(void) { return NULL; }
void bloodycord_opus_decoder_free(void *decoder) { (void)decoder; }
int32_t bloodycord_opus_decode(void *d, const uint8_t *in, size_t n, int16_t *pcm, size_t cap, int32_t fec) { (void)d; (void)in; (void)n; (void)pcm; (void)cap; (void)fec; return -1; }
int32_t bloodycord_seal_fast(void) { return 0; }
void *bloodycord_seal_new(int32_t mode, const uint8_t *key, size_t len) { (void)mode; (void)key; (void)len; return NULL; }
void bloodycord_seal_free(void *seal) { (void)seal; }
int32_t bloodycord_seal_packet(void *s, const uint8_t *in, size_t n, size_t clear, uint8_t *out, size_t cap) { (void)s; (void)in; (void)n; (void)clear; (void)out; (void)cap; return -1; }
int32_t bloodycord_seal_open(void *s, const uint8_t *in, size_t n, size_t clear, uint8_t *out, size_t cap) { (void)s; (void)in; (void)n; (void)clear; (void)out; (void)cap; return -1; }

#endif
