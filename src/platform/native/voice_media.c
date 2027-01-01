/* Opus and Discord's transport encryption for calls, over libopus, libsodium and OpenSSL 3.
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

#ifdef __linux__

#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <opus/opus.h>
#include <sodium.h>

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
    EVP_CIPHER_CTX *aes;
};

void *bloodycord_seal_new(int32_t mode, const uint8_t *key, size_t len) {
    if (len != 32 || (mode != MODE_AES && mode != MODE_XCHACHA) || sodium_init() < 0) return NULL;
    struct seal *seal = calloc(1, sizeof *seal);
    if (!seal) return NULL;
    seal->mode = mode;
    memcpy(seal->key, key, 32);
    seal->aes = EVP_CIPHER_CTX_new();
    if (!seal->aes || RAND_bytes((unsigned char *)&seal->counter, sizeof seal->counter) != 1) {
        EVP_CIPHER_CTX_free(seal->aes);
        OPENSSL_cleanse(seal, sizeof *seal);
        free(seal);
        return NULL;
    }
    return seal;
}

void bloodycord_seal_free(void *handle) {
    struct seal *seal = handle;
    EVP_CIPHER_CTX_free(seal->aes);
    OPENSSL_cleanse(seal, sizeof *seal);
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
        int n = 0, tail = 0;
        int good = EVP_EncryptInit_ex(seal->aes, EVP_aes_256_gcm(), NULL, seal->key, nonce) > 0 &&
                   EVP_EncryptUpdate(seal->aes, NULL, &n, in, (int)clear) > 0 &&
                   EVP_EncryptUpdate(seal->aes, out + clear, &n, in + clear, (int)(len - clear)) > 0 &&
                   EVP_EncryptFinal_ex(seal->aes, out + clear + n, &tail) > 0 &&
                   EVP_CIPHER_CTX_ctrl(seal->aes, EVP_CTRL_GCM_GET_TAG, SEAL_TAG, out + len) > 0;
        ERR_clear_error();
        if (!good) return -1;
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
        int n = 0, tail = 0;
        uint8_t tag[SEAL_TAG];
        memcpy(tag, in + plain, SEAL_TAG);
        int good = EVP_DecryptInit_ex(seal->aes, EVP_aes_256_gcm(), NULL, seal->key, nonce) > 0 &&
                   EVP_DecryptUpdate(seal->aes, NULL, &n, in, (int)clear) > 0 &&
                   EVP_DecryptUpdate(seal->aes, out + clear, &n, in + clear, (int)(plain - clear)) > 0 &&
                   EVP_CIPHER_CTX_ctrl(seal->aes, EVP_CTRL_GCM_SET_TAG, SEAL_TAG, tag) > 0 &&
                   EVP_DecryptFinal_ex(seal->aes, out + clear + n, &tail) > 0;
        ERR_clear_error();
        if (!good) {
            OPENSSL_cleanse(out, plain);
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
void *bloodycord_seal_new(int32_t mode, const uint8_t *key, size_t len) { (void)mode; (void)key; (void)len; return NULL; }
void bloodycord_seal_free(void *seal) { (void)seal; }
int32_t bloodycord_seal_packet(void *s, const uint8_t *in, size_t n, size_t clear, uint8_t *out, size_t cap) { (void)s; (void)in; (void)n; (void)clear; (void)out; (void)cap; return -1; }
int32_t bloodycord_seal_open(void *s, const uint8_t *in, size_t n, size_t clear, uint8_t *out, size_t cap) { (void)s; (void)in; (void)n; (void)clear; (void)out; (void)cap; return -1; }

#endif
