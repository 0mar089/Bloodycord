/* PulseAudio, for voice_audio.c. Its own thread answers, and all its state is behind its main loop's lock. */
#include <pulse/pulseaudio.h>

struct audio {
    struct common common;
    pa_threaded_mainloop *loop;
    pa_context *context;
    pa_stream *in, *out;
    int in_state, out_state, ready;   /* ready: 0 connecting, 1 connected, 2 failed. */
    struct device devices[DEVICES], found[DEVICES];
    int device_count, found_count, listing;
    uint32_t version;                 /* Grows when the devices change. */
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
        heard_come(&audio->common, data, got / 2);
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
        playing_go(&audio->common, data, room / 2);
        if (pa_stream_write(stream, data, room, NULL, 0, PA_SEEK_RELATIVE) < 0) return;
        bytes -= room;
    }
}

void bloodycord_audio_free(void *handle);

void *bloodycord_audio_new(void) {
    struct audio *audio = calloc(1, sizeof *audio);
    if (!audio) return NULL;
    common_start(&audio->common);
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
    if (!stream) return;
    pa_stream_set_state_callback(stream, NULL, NULL);
    pa_stream_set_read_callback(stream, NULL, NULL);
    pa_stream_set_write_callback(stream, NULL, NULL);
    pa_stream_disconnect(stream);
    pa_stream_unref(stream);
    queue_reset(&audio->common, output);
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
    common_end(&audio->common);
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
            sizes.tlength = FRAME * 2 * 2;   /* 40 ms. */
            sizes.minreq = FRAME;             /* 10 ms. */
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

uint32_t bloodycord_audio_version(void *handle) {
    struct audio *audio = handle;
    pa_threaded_mainloop_lock(audio->loop);
    uint32_t version = audio->version;
    pa_threaded_mainloop_unlock(audio->loop);
    return version;
}

static int32_t list_devices(struct audio *audio, uint8_t *out, size_t cap) {
    pa_threaded_mainloop_lock(audio->loop);
    int32_t size = write_devices(audio->devices, audio->device_count, out, cap);
    pa_threaded_mainloop_unlock(audio->loop);
    return size;
}
