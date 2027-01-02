/* Runs the native side of calls and of signing in on the computer that it is built on, without a window, an account
 * or anything from the network: the codec, both encryptions, libdave, the devices, RSA and, when asked with
 * `secrets`, the system's store for tokens, with a made-up one. CI runs it on Windows and macOS. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#define rest(ms) Sleep(ms)
#else
#include <unistd.h>
#define rest(ms) usleep((ms) * 1000)
#endif

void *bloodycord_opus_encoder(int32_t);
int32_t bloodycord_opus_encode(void *, const int16_t *, size_t, uint8_t *, size_t);
void *bloodycord_opus_decoder(void);
int32_t bloodycord_opus_decode(void *, const uint8_t *, size_t, int16_t *, size_t, int32_t);
int32_t bloodycord_seal_fast(void);
void *bloodycord_seal_new(int32_t, const uint8_t *, size_t);
void bloodycord_seal_free(void *);
int32_t bloodycord_seal_packet(void *, const uint8_t *, size_t, size_t, uint8_t *, size_t);
int32_t bloodycord_seal_open(void *, const uint8_t *, size_t, size_t, uint8_t *, size_t);
int32_t bloodycord_dave_version(void);
void *bloodycord_dave_new(uint64_t, uint64_t);
void bloodycord_dave_free(void *);
int32_t bloodycord_dave_start(void *, int32_t, uint8_t *, size_t);
void *bloodycord_audio_new(void);
void bloodycord_audio_free(void *);
int32_t bloodycord_audio_open(void *, int32_t, const uint8_t *, size_t);
int32_t bloodycord_audio_state(void *, int32_t);
int32_t bloodycord_audio_room(void *);
int32_t bloodycord_audio_read(void *, int16_t *, size_t);
void bloodycord_audio_write(void *, const int16_t *, size_t);
uint32_t bloodycord_audio_version(void *);
int32_t bloodycord_audio_devices(void *, uint8_t *, size_t);
void *bloodycord_rsa_new(void);
void bloodycord_rsa_free(void *);
int32_t bloodycord_rsa_spki(void *, uint8_t *, size_t, uint64_t *);
int32_t bloodycord_rsa_decrypt(void *, const uint8_t *, size_t, uint8_t *, size_t, uint64_t *);
int32_t bloodycord_rsa_encrypt(void *, const uint8_t *, size_t, uint8_t *, size_t, uint64_t *);
int32_t bloodycord_secret_save(int64_t, const uint8_t *, size_t);
int32_t bloodycord_secret_load(int64_t, uint8_t *, size_t);
int32_t bloodycord_secret_clear(int64_t);

/* A computer of CI sleeps for much longer than asked. */
static double now(void) { struct timespec t; timespec_get(&t, TIME_UTC); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }

static int failed;
static void good(const char *what, int yes) { printf("  %s  %s\n", yes ? "ok" : "FAILED", what); fflush(stdout); failed += !yes; }

int main(int count, char **words) {
    static int16_t pcm[1920], heard[1920 * 6];
    static uint8_t packet[1500], sealed[1600], open[1600], big[70000];
    for (int i = 0; i < 1920; i++) pcm[i] = (int16_t)(i / 96 % 2 ? 8000 : -8000);
    void *encoder = bloodycord_opus_encoder(64000), *decoder = bloodycord_opus_decoder();
    int32_t len = encoder ? bloodycord_opus_encode(encoder, pcm, 1920, packet, sizeof packet) : -1;
    good("Opus codes and decodes 20 ms", len > 3 && decoder && bloodycord_opus_decode(decoder, packet, (size_t)len, heard, 1920 * 6, 0) == 960);
    uint8_t key[32] = {7};
    printf("      AES on this processor: %s\n", bloodycord_seal_fast() ? "yes" : "no");
    for (int32_t mode = bloodycord_seal_fast() ? 1 : 2; mode <= 2; mode++) {
        void *seal = bloodycord_seal_new(mode, key, 32);
        int32_t n = seal ? bloodycord_seal_packet(seal, packet, 100, 12, sealed, sizeof sealed) : -1;
        good(mode == 1 ? "AES-256-GCM opens what it closed" : "XChaCha20 opens what it closed",
             n == 120 && bloodycord_seal_open(seal, sealed, 120, 12, open, sizeof open) == 100 && !memcmp(open, packet, 100));
        sealed[50] ^= 1;
        good("and refuses a change", seal && bloodycord_seal_open(seal, sealed, 120, 12, open, sizeof open) < 0);
        if (seal) bloodycord_seal_free(seal);
    }
    good("libdave is beside the program and opens", bloodycord_dave_version() >= 1);
    void *group = bloodycord_dave_new(1, 2);
    good("libdave makes a key package", group && bloodycord_dave_start(group, 1, big, sizeof big) > 100);
    if (group) bloodycord_dave_free(group);

    void *rsa = bloodycord_rsa_new();
    uint64_t n = 0, m = 0;
    good("RSA makes a key", rsa && bloodycord_rsa_spki(rsa, big, sizeof big, &n) == 0 && n == 294);
    good("RSA opens what it closed", rsa && bloodycord_rsa_encrypt(rsa, (const uint8_t *)"nonce", 5, sealed, 256, &n) == 0 && n == 256 &&
         bloodycord_rsa_decrypt(rsa, sealed, 256, open, 256, &m) == 0 && m == 5 && !memcmp(open, "nonce", 5));
    if (rsa) bloodycord_rsa_free(rsa);

    if (count > 1 && !strcmp(words[1], "secrets")) {
        const int64_t nobody = -7;
        good("the store keeps a made-up token", bloodycord_secret_save(nobody, (const uint8_t *)"made-up", 7) == 0 &&
             bloodycord_secret_load(nobody, open, sizeof open) == 7 && !memcmp(open, "made-up", 7));
        good("and forgets it", bloodycord_secret_clear(nobody) == 0 && bloodycord_secret_load(nobody, open, sizeof open) == 0 && bloodycord_secret_clear(nobody) == 0);
    }

    void *audio = bloodycord_audio_new();
    good("the sound system answers", audio != NULL);
    if (audio) {
        for (int i = 0; i < 100 && !bloodycord_audio_version(audio); i++) rest(20);
        int32_t size = bloodycord_audio_devices(audio, big, sizeof big);
        int ins = 0, outs = 0;
        for (int32_t i = 0; i < size; i++) if (i == 0 || big[i - 1] == '\n') { ins += big[i] == 'i'; outs += big[i] == 'o'; }
        printf("      %d microphones and %d speakers\n", ins, outs);
        good("the devices are listed", bloodycord_audio_version(audio) != 0 && size >= 0);
        /* A computer of CI has none, and then opening must fail instead of hanging. */
        if (outs) {
            static const int16_t nothing[1920];
            long played = 0;
            good("the speakers open", bloodycord_audio_open(audio, 1, (const uint8_t *)"", 0) == 0);
            double from = now();
            while (now() - from < 2) { for (int room = bloodycord_audio_room(audio); room-- > 0; played++) bloodycord_audio_write(audio, nothing, 1920); rest(10); }
            double wanted = (now() - from) * 50;
            printf("      %ld frames of 20 ms where the clock says %.0f\n", played, wanted);
            good("they take sound at their own pace", played > wanted * .85 && played < wanted * 1.15 + 15 && bloodycord_audio_state(audio, 1) == 2);
        } else good("without speakers opening fails", bloodycord_audio_open(audio, 1, (const uint8_t *)"", 0) != 0);
        if (ins) {
            long came = 0;
            int opened = bloodycord_audio_open(audio, 0, (const uint8_t *)"", 0) == 0;
            double from = now();
            while (now() - from < 2) { while (bloodycord_audio_read(audio, heard, 1920) > 0) came++; rest(10); }
            /* A system can refuse the microphone to a program that nobody allowed. */
            printf("      microphone: %s, %ld frames in 2 s\n", opened ? "open" : "refused", came);
        }
        bloodycord_audio_free(audio);
    }
    printf("%d failed\n", failed);
    return failed ? 1 : 0;
}
