/* Microphone and speakers for calls, through PulseAudio's client library, which PipeWire also answers.
 *
 * PulseAudio's own thread moves the sound between the devices and two bounded queues, so nothing here waits
 * for a device. All state is behind the main loop's lock. A chosen device that goes away fails its stream
 * instead of moving to another one, so that the caller decides and tells the person. */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define FRAME 1920u          /* 20 ms, stereo, 48 kHz. */
#define HEARD_MOST (FRAME * 5)
#define PLAY_MOST (FRAME * 8)
#define PLAY_KEEP (FRAME * 3)
#define DEVICES 48

#define STREAM_OFF 0
#define STREAM_OPENING 1
#define STREAM_RUNNING 2
#define STREAM_LOST 3

#ifdef __linux__

#include <pulse/pulseaudio.h>
#include <stdio.h>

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

struct device { int output; char name[256], label[256]; };

struct audio {
    pa_threaded_mainloop *loop;
    pa_context *context;
    pa_stream *in, *out;
    int in_state, out_state, ready;   /* ready: 0 connecting, 1 connected, 2 failed. */
    struct ring heard, playing;
    struct device devices[DEVICES], found[DEVICES];
    int device_count, found_count, listing;
    uint32_t version;                 /* Grows when the devices change. */
    int16_t heard_data[HEARD_MOST], play_data[PLAY_MOST];
};

static void note(struct audio *audio, int output, const char *name, const char *label) {
    if (audio->found_count == DEVICES || !name) return;
    struct device *device = &audio->found[audio->found_count++];
    device->output = output;
    snprintf(device->name, sizeof device->name, "%s", name);
    snprintf(device->label, sizeof device->label, "%s", label ? label : name);
    for (char *c = device->label; *c; c++) if ((unsigned char)*c < 32) *c = ' ';
}

static void listed(struct audio *audio) {
    if (--audio->listing) return;
    memcpy(audio->devices, audio->found, sizeof audio->devices);
    audio->device_count = audio->found_count;
    audio->version++;
}

static void on_sink(pa_context *c, const pa_sink_info *info, int end, void *user) {
    (void)c;
    if (end) listed(user);
    else note(user, 1, info->name, info->description);
}

static void on_source(pa_context *c, const pa_source_info *info, int end, void *user) {
    (void)c;
    if (end) listed(user);
    else if (info->monitor_of_sink == PA_INVALID_INDEX) note(user, 0, info->name, info->description);
}

static void refresh(struct audio *audio) {
    if (audio->listing) return;
    audio->found_count = 0;
    audio->listing = 2;
    pa_operation *a = pa_context_get_source_info_list(audio->context, on_source, audio);
    pa_operation *b = pa_context_get_sink_info_list(audio->context, on_sink, audio);
    if (a) pa_operation_unref(a); else audio->listing--;
    if (b) pa_operation_unref(b); else audio->listing--;
}

static void on_change(pa_context *c, pa_subscription_event_type_t type, uint32_t index, void *user) {
    (void)c; (void)index;
    if ((type & PA_SUBSCRIPTION_EVENT_TYPE_MASK) != PA_SUBSCRIPTION_EVENT_CHANGE) refresh(user);
}

static void on_context(pa_context *context, void *user) {
    struct audio *audio = user;
    pa_context_state_t state = pa_context_get_state(context);
    if (state == PA_CONTEXT_READY) {
        audio->ready = 1;
        pa_context_set_subscribe_callback(context, on_change, audio);
        pa_operation *asked = pa_context_subscribe(context, PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SOURCE, NULL, NULL);
        if (asked) pa_operation_unref(asked);
        refresh(audio);
    } else if (!PA_CONTEXT_IS_GOOD(state)) {
        audio->ready = 2;
        if (audio->in) audio->in_state = STREAM_LOST;
        if (audio->out) audio->out_state = STREAM_LOST;
    }
}

static void on_stream(pa_stream *stream, void *user) {
    struct audio *audio = user;
    int *state = stream == audio->in ? &audio->in_state : stream == audio->out ? &audio->out_state : NULL;
    if (!state) return;
    pa_stream_state_t now = pa_stream_get_state(stream);
    if (now == PA_STREAM_READY) *state = STREAM_RUNNING;
    else if (!PA_STREAM_IS_GOOD(now)) *state = STREAM_LOST;
}

static void on_heard(pa_stream *stream, size_t bytes, void *user) {
    struct audio *audio = user;
    (void)bytes;
    while (pa_stream_readable_size(stream) > 0) {
        const void *data = NULL;
        size_t got = 0;
        if (pa_stream_peek(stream, &data, &got) < 0 || got == 0) return;
        push(&audio->heard, data, got / 2);   /* No data means a hole, which is silence. */
        pa_stream_drop(stream);
    }
}

static void on_wanted(pa_stream *stream, size_t bytes, void *user) {
    struct audio *audio = user;
    while (bytes >= 4) {
        void *data = NULL;
        size_t room = bytes;
        if (pa_stream_begin_write(stream, &data, &room) < 0 || !data) return;
        if (room > bytes) room = bytes;
        room -= room % 4;
        if (!room) { pa_stream_cancel_write(stream); return; }
        size_t got = pull(&audio->playing, data, room / 2);
        memset((int16_t *)data + got, 0, room - got * 2);
        if (pa_stream_write(stream, data, room, NULL, 0, PA_SEEK_RELATIVE) < 0) return;
        bytes -= room;
    }
}

void bloodycord_audio_free(void *handle);

void *bloodycord_audio_new(void) {
    struct audio *audio = calloc(1, sizeof *audio);
    if (!audio) return NULL;
    audio->heard = (struct ring){audio->heard_data, HEARD_MOST, 0, 0};
    audio->playing = (struct ring){audio->play_data, PLAY_MOST, 0, 0};
    audio->loop = pa_threaded_mainloop_new();
    if (audio->loop) audio->context = pa_context_new(pa_threaded_mainloop_get_api(audio->loop), "Bloodycord");
    if (!audio->context) { bloodycord_audio_free(audio); return NULL; }
    pa_context_set_state_callback(audio->context, on_context, audio);
    if (pa_context_connect(audio->context, NULL, PA_CONTEXT_NOAUTOSPAWN, NULL) < 0) audio->ready = 2;
    if (pa_threaded_mainloop_start(audio->loop) < 0) { bloodycord_audio_free(audio); return NULL; }
    return audio;
}

static void end_stream(struct audio *audio, int output) {
    pa_stream **slot = output ? &audio->out : &audio->in;
    pa_stream *stream = *slot;
    *slot = NULL;
    *(output ? &audio->out_state : &audio->in_state) = STREAM_OFF;
    struct ring *ring = output ? &audio->playing : &audio->heard;
    memset(ring->data, 0, ring->cap * sizeof *ring->data);
    ring->at = ring->len = 0;
    if (!stream) return;
    pa_stream_set_state_callback(stream, NULL, NULL);
    pa_stream_set_read_callback(stream, NULL, NULL);
    pa_stream_set_write_callback(stream, NULL, NULL);
    pa_stream_disconnect(stream);
    pa_stream_unref(stream);
}

void bloodycord_audio_free(void *handle) {
    struct audio *audio = handle;
    if (audio->context) {
        pa_threaded_mainloop_lock(audio->loop);
        end_stream(audio, 0);
        end_stream(audio, 1);
        pa_context_set_state_callback(audio->context, NULL, NULL);
        pa_context_set_subscribe_callback(audio->context, NULL, NULL);
        pa_context_disconnect(audio->context);
        pa_context_unref(audio->context);
        pa_threaded_mainloop_unlock(audio->loop);
    }
    if (audio->loop) {
        pa_threaded_mainloop_stop(audio->loop);
        pa_threaded_mainloop_free(audio->loop);
    }
    memset(audio, 0, sizeof *audio);
    free(audio);
}

int32_t bloodycord_audio_ready(void *handle) {
    struct audio *audio = handle;
    pa_threaded_mainloop_lock(audio->loop);
    int32_t ready = audio->ready;
    pa_threaded_mainloop_unlock(audio->loop);
    return ready;
}

/* Opens a device in place of the one before. No name means the system's default, which it follows. */
int32_t bloodycord_audio_open(void *handle, int32_t output, const uint8_t *name, size_t len) {
    struct audio *audio = handle;
    char device[256];
    if (len >= sizeof device) return -1;
    memcpy(device, name, len);
    device[len] = 0;
    pa_threaded_mainloop_lock(audio->loop);
    end_stream(audio, output);
    int32_t status = -1;
    pa_sample_spec spec = {.format = PA_SAMPLE_S16NE, .rate = 48000, .channels = 2};
    pa_stream *stream = audio->ready == 1 ? pa_stream_new(audio->context, output ? "Call" : "Microphone", &spec, NULL) : NULL;
    if (stream) {
        pa_buffer_attr sizes = {.maxlength = (uint32_t)-1, .tlength = (uint32_t)-1, .prebuf = (uint32_t)-1, .minreq = (uint32_t)-1, .fragsize = (uint32_t)-1};
        pa_stream_flags_t flags = PA_STREAM_ADJUST_LATENCY | (len ? PA_STREAM_DONT_MOVE : 0);
        pa_stream_set_state_callback(stream, on_stream, audio);
        if (output) {
            audio->out = stream;
            audio->out_state = STREAM_OPENING;
            sizes.tlength = FRAME * 2 * 3;
            sizes.minreq = FRAME;
            pa_stream_set_write_callback(stream, on_wanted, audio);
            status = pa_stream_connect_playback(stream, len ? device : NULL, &sizes, flags, NULL, NULL);
        } else {
            audio->in = stream;
            audio->in_state = STREAM_OPENING;
            sizes.fragsize = FRAME;
            pa_stream_set_read_callback(stream, on_heard, audio);
            status = pa_stream_connect_record(stream, len ? device : NULL, &sizes, flags);
        }
        if (status < 0) end_stream(audio, output);
    }
    pa_threaded_mainloop_unlock(audio->loop);
    return status < 0 ? -1 : 0;
}

void bloodycord_audio_stop(void *handle, int32_t output) {
    struct audio *audio = handle;
    pa_threaded_mainloop_lock(audio->loop);
    end_stream(audio, output);
    pa_threaded_mainloop_unlock(audio->loop);
}

int32_t bloodycord_audio_state(void *handle, int32_t output) {
    struct audio *audio = handle;
    pa_threaded_mainloop_lock(audio->loop);
    int32_t state = output ? audio->out_state : audio->in_state;
    pa_threaded_mainloop_unlock(audio->loop);
    return state;
}

/* 1 when a whole frame waited. Without one it takes nothing. */
int32_t bloodycord_audio_read(void *handle, int16_t *out, size_t count) {
    struct audio *audio = handle;
    pa_threaded_mainloop_lock(audio->loop);
    int32_t full = audio->heard.len >= count;
    if (full) pull(&audio->heard, out, count);
    pa_threaded_mainloop_unlock(audio->loop);
    return full;
}

void bloodycord_audio_write(void *handle, const int16_t *in, size_t count) {
    struct audio *audio = handle;
    pa_threaded_mainloop_lock(audio->loop);
    if (audio->out_state == STREAM_RUNNING) {
        /* The device is slower than the call's clock: dropping the oldest keeps the delay short. */
        if (audio->playing.len + count > PLAY_MOST) {
            size_t drop = audio->playing.len - PLAY_KEEP;
            audio->playing.at = (audio->playing.at + drop) % audio->playing.cap;
            audio->playing.len = PLAY_KEEP;
        }
        push(&audio->playing, in, count);
    }
    pa_threaded_mainloop_unlock(audio->loop);
}

uint32_t bloodycord_audio_version(void *handle) {
    struct audio *audio = handle;
    pa_threaded_mainloop_lock(audio->loop);
    uint32_t version = audio->version;
    pa_threaded_mainloop_unlock(audio->loop);
    return version;
}

/* One line for each device: `i` or `o`, its name and its description, with tabs between. */
int32_t bloodycord_audio_devices(void *handle, uint8_t *out, size_t cap) {
    struct audio *audio = handle;
    size_t at = 0;
    pa_threaded_mainloop_lock(audio->loop);
    for (int i = 0; i < audio->device_count; i++) {
        struct device *device = &audio->devices[i];
        int n = snprintf((char *)out + at, cap - at, "%c\t%s\t%s\n", device->output ? 'o' : 'i', device->name, device->label);
        if (n < 0 || (size_t)n >= cap - at) break;
        at += (size_t)n;
    }
    pa_threaded_mainloop_unlock(audio->loop);
    return (int32_t)at;
}

#else

void *bloodycord_audio_new(void) { return NULL; }
void bloodycord_audio_free(void *a) { (void)a; }
int32_t bloodycord_audio_ready(void *a) { (void)a; return 2; }
int32_t bloodycord_audio_open(void *a, int32_t o, const uint8_t *n, size_t len) { (void)a; (void)o; (void)n; (void)len; return -1; }
void bloodycord_audio_stop(void *a, int32_t o) { (void)a; (void)o; }
int32_t bloodycord_audio_state(void *a, int32_t o) { (void)a; (void)o; return STREAM_LOST; }
int32_t bloodycord_audio_read(void *a, int16_t *out, size_t n) { (void)a; (void)out; (void)n; return 0; }
void bloodycord_audio_write(void *a, const int16_t *in, size_t n) { (void)a; (void)in; (void)n; }
uint32_t bloodycord_audio_version(void *a) { (void)a; return 0; }
int32_t bloodycord_audio_devices(void *a, uint8_t *out, size_t cap) { (void)a; (void)out; (void)cap; return 0; }

#endif
