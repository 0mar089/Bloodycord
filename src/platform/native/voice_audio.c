/* Microphone and speakers for calls.
 *
 * The devices' own threads move sound between them and two bounded queues, so nothing here waits for a device.
 * PulseAudio's client library is the way on Linux, which PipeWire also answers (`voice_pulse.inc`), and miniaudio
 * on Windows and macOS (`voice_mini.inc`). A chosen device that goes away fails its stream instead of moving to
 * another one, so that the caller decides and tells the person.
 *
 * The speakers set the pace of what plays: they ask, and the caller makes as much as they used. A computer's
 * sound clock never agrees with its other clock, so any other way runs dry or piles up, and both are heard. */
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHANNEL 960u         /* 20 ms at 48 kHz. */
#define FRAME 1920u          /* The same, for both channels. */
#define HEARD_MOST (FRAME * 12)
#define PLAY_MOST (FRAME * 16)
#define FAR_MOST (CHANNEL * 16)
#define ECHO_TAIL 12000      /* An echo may come up to 250 ms after its sound. */
#define DEVICES 48

#define STREAM_OFF 0
#define STREAM_OPENING 1
#define STREAM_RUNNING 2
#define STREAM_LOST 3

#define CLEAN_NOISE 1
#define CLEAN_ECHO 2
#define CLEAN_GAIN 4

#if defined(__linux__) || defined(_WIN32) || defined(__APPLE__)

#include <speex/speex_echo.h>
#include <speex/speex_preprocess.h>

#ifdef _WIN32
#include <windows.h>
typedef SRWLOCK lock_t;
#define lock_init(l) InitializeSRWLock(l)
#define lock_take(l) AcquireSRWLockExclusive(l)
#define lock_give(l) ReleaseSRWLockExclusive(l)
#define lock_end(l) ((void)(l))
#else
#include <pthread.h>
typedef pthread_mutex_t lock_t;
#define lock_init(l) pthread_mutex_init(l, NULL)
#define lock_take(l) pthread_mutex_lock(l)
#define lock_give(l) pthread_mutex_unlock(l)
#define lock_end(l) pthread_mutex_destroy(l)
#endif

struct ring { int16_t *data; size_t cap, at, len; };

static void push(struct ring *ring, const int16_t *in, size_t count) {
    if (count > ring->cap) { if (in) in += count - ring->cap; count = ring->cap; }
    if (ring->len + count > ring->cap) {
        size_t drop = ring->len + count - ring->cap;
        ring->at = (ring->at + drop) % ring->cap;
        ring->len -= drop;
    }
    for (size_t i = 0; i < count; i++) ring->data[(ring->at + ring->len + i) % ring->cap] = in ? in[i] : 0;
    ring->len += count;
}

static size_t pull(struct ring *ring, int16_t *out, size_t count) {
    if (count > ring->len) count = ring->len;
    for (size_t i = 0; i < count; i++) out[i] = ring->data[(ring->at + i) % ring->cap];
    ring->at = (ring->at + count) % ring->cap;
    ring->len -= count;
    return count;
}

static void clear(struct ring *ring) {
    memset(ring->data, 0, ring->cap * sizeof *ring->data);
    ring->at = ring->len = 0;
}

struct device { int output; char name[256], label[256]; };

/* What both ways of reaching the devices share. */
struct common {
    lock_t lock;                      /* Of the queues and everything about their lengths. */
    struct ring heard, playing, played_back;
    size_t chunk, recent, spare;      /* The most the speakers ask for at once, and what running dry added. */
    unsigned asked, calm;
    int primed;                       /* Enough waits to play. */
    unsigned dry;
    float volume_in, volume_out;
    int clean, built;                 /* What the person wants, and what the state below was made for. */
    SpeexEchoState *echo;
    SpeexPreprocessState *tidy;
    int following;                    /* The far sound is in step with the microphone. */
    int16_t heard_data[HEARD_MOST], play_data[PLAY_MOST], far_data[FAR_MOST];
};

static void common_start(struct common *c) {
    lock_init(&c->lock);
    c->heard = (struct ring){c->heard_data, HEARD_MOST, 0, 0};
    c->playing = (struct ring){c->play_data, PLAY_MOST, 0, 0};
    c->played_back = (struct ring){c->far_data, FAR_MOST, 0, 0};
    c->volume_in = c->volume_out = 1.0f;
}

static void unbuild(struct common *c) {
    if (c->tidy) speex_preprocess_state_destroy(c->tidy);
    if (c->echo) speex_echo_state_destroy(c->echo);
    c->tidy = NULL;
    c->echo = NULL;
    c->built = 0;
}

static void common_end(struct common *c) {
    unbuild(c);
    lock_end(&c->lock);
}

/* How much should wait for the speakers: what they take at once, half a frame for the caller's own pace, and more
 * after they ran dry. */
static size_t cushion(const struct common *c) {
    size_t most = c->chunk > FRAME ? c->chunk : FRAME;
    size_t want = most + FRAME / 2 + c->spare;
    return want > FRAME * 10 ? FRAME * 10 : want;
}

/* The microphone's thread brings sound. No data means a hole, which is silence. */
static void heard_come(struct common *c, const int16_t *data, size_t count) {
    lock_take(&c->lock);
    push(&c->heard, data, count);
    lock_give(&c->lock);
}

/* Softens one edge of a stretch of sound, so that it doesn't click. */
static void fade(int16_t *data, size_t count, int in) {
    size_t pairs = count / 2;
    for (size_t i = 0; i < pairs; i++) {
        float part = (float)(in ? i : pairs - 1 - i) / (float)pairs;
        data[i * 2] = (int16_t)((float)data[i * 2] * part);
        data[i * 2 + 1] = (int16_t)((float)data[i * 2 + 1] * part);
    }
}

/* The speakers' thread takes sound. What isn't there is silence. */
static void playing_go(struct common *c, int16_t *out, size_t count) {
    lock_take(&c->lock);
    /* The first time it asks for its whole buffer, which says nothing about later. */
    if (c->asked++ > 0 && count <= FRAME * 6) {
        if (count > c->recent) c->recent = count;
        if (c->recent > c->chunk) c->chunk = c->recent;
        if (c->asked % 256 == 0) { c->chunk = c->recent; c->recent = 0; }
    }
    size_t got = 0;
    int start = 0;
    if (!c->primed && c->playing.len >= cushion(c)) c->primed = start = 1;
    if (c->primed) {
        got = pull(&c->playing, out, count);
        if (start) fade(out, got < FRAME / 4 ? got : FRAME / 4, 1);
        if (got < count) {
            size_t tail = got < FRAME / 4 ? got : FRAME / 4;
            fade(out + got - tail, tail, 0);
            c->primed = 0;
            c->dry++;
            c->calm = 0;
            if (c->spare < FRAME * 4) c->spare += FRAME / 2;
        } else if (++c->calm > 3000) {
            /* About half a minute without trouble: the extra delay isn't needed any more. */
            c->calm = 0;
            if (c->spare >= FRAME / 2) c->spare -= FRAME / 2;
        }
    }
    memset(out + got, 0, (count - got) * sizeof *out);
    if (c->volume_out != 1.0f) {
        for (size_t i = 0; i < got; i++) {
            float v = (float)out[i] * c->volume_out;
            out[i] = (int16_t)(v > 32767.0f ? 32767.0f : v < -32768.0f ? -32768.0f : v);
        }
    }
    if (c->clean & CLEAN_ECHO) {
        for (size_t i = 0; i + 1 < count; i += 2) {
            int16_t both = (int16_t)(((int)out[i] + out[i + 1]) / 2);
            push(&c->played_back, &both, 1);
        }
    }
    lock_give(&c->lock);
}

static void queue_reset(struct common *c, int output) {
    lock_take(&c->lock);
    clear(output ? &c->playing : &c->heard);
    if (output) { c->primed = 0; c->asked = 0; c->chunk = c->recent = 0; c->spare = 0; c->calm = 0; }
    clear(&c->played_back);
    c->following = 0;
    lock_give(&c->lock);
}

static void build(struct common *c, int clean) {
    unbuild(c);
    int rate = 48000, on = 1, off = 0;
    c->built = clean;
    if (!clean) return;
    c->tidy = speex_preprocess_state_init((int)CHANNEL, rate);
    if (!c->tidy) return;
    speex_preprocess_ctl(c->tidy, SPEEX_PREPROCESS_SET_DENOISE, clean & CLEAN_NOISE ? &on : &off);
    int least = -25;
    speex_preprocess_ctl(c->tidy, SPEEX_PREPROCESS_SET_NOISE_SUPPRESS, &least);
    if (clean & CLEAN_GAIN) {
        float level = 9000;
        int most = 24;
        speex_preprocess_ctl(c->tidy, SPEEX_PREPROCESS_SET_AGC, &on);
        speex_preprocess_ctl(c->tidy, SPEEX_PREPROCESS_SET_AGC_LEVEL, &level);
        speex_preprocess_ctl(c->tidy, SPEEX_PREPROCESS_SET_AGC_MAX_GAIN, &most);
    }
    if (clean & CLEAN_ECHO) {
        c->echo = speex_echo_state_init((int)CHANNEL, ECHO_TAIL);
        if (c->echo) {
            speex_echo_ctl(c->echo, SPEEX_ECHO_SET_SAMPLING_RATE, &rate);
            speex_preprocess_ctl(c->tidy, SPEEX_PREPROCESS_SET_ECHO_STATE, c->echo);
        }
    }
}

/* Takes 20 ms of the microphone and cleans them. 1 when they were all there. */
static int32_t heard_take(struct common *c, int16_t *out, size_t count) {
    int16_t loud[CHANNEL] = {0}, mine[CHANNEL], clean[CHANNEL];
    if (count != FRAME) return 0;
    lock_take(&c->lock);
    int full = c->heard.len >= count;
    int wanted = c->clean;
    float volume = c->volume_in;
    if (full) {
        pull(&c->heard, out, count);
        if (wanted & CLEAN_ECHO) {
            /* One frame of what played goes with each frame heard, so that the distance between both stays. */
            if (c->following ? c->played_back.len > CHANNEL * 6 : c->played_back.len >= CHANNEL * 2) {
                /* Older sound would come after its own echo. */
                size_t old = c->played_back.len - CHANNEL * 2;
                c->played_back.at = (c->played_back.at + old) % c->played_back.cap;
                c->played_back.len -= old;
                c->following = 1;
            }
            if (c->following && c->played_back.len < CHANNEL) c->following = 0;
            if (c->following) pull(&c->played_back, loud, CHANNEL);
        }
    }
    lock_give(&c->lock);
    if (!full) return 0;
    if (wanted != c->built) build(c, wanted);
    if (c->tidy) {
        for (size_t i = 0; i < CHANNEL; i++) mine[i] = (int16_t)(((int)out[i * 2] + out[i * 2 + 1]) / 2);
        if (c->echo) speex_echo_cancellation(c->echo, mine, loud, clean);
        else memcpy(clean, mine, sizeof clean);
        speex_preprocess_run(c->tidy, clean);
        for (size_t i = 0; i < CHANNEL; i++) out[i * 2] = out[i * 2 + 1] = clean[i];
    }
    if (volume != 1.0f) {
        for (size_t i = 0; i < count; i++) {
            float v = (float)out[i] * volume;
            out[i] = (int16_t)(v > 32767.0f ? 32767.0f : v < -32768.0f ? -32768.0f : v);
        }
    }
    return 1;
}

static void playing_come(struct common *c, const int16_t *in, size_t count) {
    lock_take(&c->lock);
    push(&c->playing, in, count);
    lock_give(&c->lock);
}

/* How many frames of 20 ms the speakers have room for now. */
static int32_t playing_room(struct common *c) {
    lock_take(&c->lock);
    size_t want = cushion(c), len = c->playing.len;
    lock_give(&c->lock);
    return len >= want ? 0 : (int32_t)((want - len + FRAME - 1) / FRAME);
}

/* One line for each device: `i` or `o`, its name and its description, with tabs between. */
static int32_t write_devices(const struct device *devices, int count, uint8_t *out, size_t cap) {
    size_t at = 0;
    for (int i = 0; i < count; i++) {
        const struct device *device = &devices[i];
        int n = snprintf((char *)out + at, cap - at, "%c\t%s\t%s\n", device->output ? 'o' : 'i', device->name, device->label);
        if (n < 0 || (size_t)n >= cap - at) break;
        at += (size_t)n;
    }
    return (int32_t)at;
}

#if defined(__linux__) && !defined(BLOODYCORD_MINIAUDIO)
#include "voice_pulse.inc"
#else
#include "voice_mini.inc"
#endif

/* The rest is the same for both. `struct audio` starts with `struct common`. */

int32_t bloodycord_audio_read(void *handle, int16_t *out, size_t count) { return heard_take(handle, out, count); }
void bloodycord_audio_write(void *handle, const int16_t *in, size_t count) { playing_come(handle, in, count); }
int32_t bloodycord_audio_room(void *handle) { return playing_room(handle); }

/* How often the speakers ran dry, which only a slow computer does. */
uint32_t bloodycord_audio_dry(void *handle) {
    struct common *c = handle;
    lock_take(&c->lock);
    uint32_t dry = c->dry;
    lock_give(&c->lock);
    return dry;
}

void bloodycord_audio_tune(void *handle, int32_t clean, int32_t in_percent, int32_t out_percent) {
    struct common *c = handle;
    lock_take(&c->lock);
    if ((clean ^ c->clean) & CLEAN_ECHO) { clear(&c->played_back); c->following = 0; }
    c->clean = clean;
    c->volume_in = (float)in_percent / 100.0f;
    c->volume_out = (float)out_percent / 100.0f;
    lock_give(&c->lock);
}

int32_t bloodycord_audio_devices(void *handle, uint8_t *out, size_t cap) { return list_devices(handle, out, cap); }

#else

void *bloodycord_audio_new(void) { return NULL; }
void bloodycord_audio_free(void *a) { (void)a; }
int32_t bloodycord_audio_ready(void *a) { (void)a; return 2; }
int32_t bloodycord_audio_open(void *a, int32_t o, const uint8_t *n, size_t len) { (void)a; (void)o; (void)n; (void)len; return -1; }
void bloodycord_audio_stop(void *a, int32_t o) { (void)a; (void)o; }
int32_t bloodycord_audio_state(void *a, int32_t o) { (void)a; (void)o; return STREAM_LOST; }
int32_t bloodycord_audio_read(void *a, int16_t *out, size_t n) { (void)a; (void)out; (void)n; return 0; }
void bloodycord_audio_write(void *a, const int16_t *in, size_t n) { (void)a; (void)in; (void)n; }
int32_t bloodycord_audio_room(void *a) { (void)a; return 0; }
uint32_t bloodycord_audio_dry(void *a) { (void)a; return 0; }
void bloodycord_audio_tune(void *a, int32_t c, int32_t i, int32_t o) { (void)a; (void)c; (void)i; (void)o; }
uint32_t bloodycord_audio_version(void *a) { (void)a; return 0; }
int32_t bloodycord_audio_devices(void *a, uint8_t *out, size_t cap) { (void)a; (void)out; (void)cap; return 0; }

#endif
