/* miniaudio, for voice_audio.c: WASAPI on Windows and Core Audio on macOS. On Linux only a check builds it. */
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#define MA_API static
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "vendor/miniaudio.h"
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

/* How often the devices are looked at again. */
#define LOOK_MS 2000

struct audio {
    struct common common;
    ma_context context;
    lock_t state;                     /* Of everything below. The devices' threads only take `common.lock`. */
    ma_device in, out;
    int has_in, has_out;
    volatile ma_uint32 in_lost, out_lost;
    struct device devices[DEVICES];
    ma_device_id ids[DEVICES];
    int device_count;
    uint32_t version;
    ma_thread looker;
    volatile ma_uint32 over;
};

static void on_sound(ma_device *device, void *out, const void *in, ma_uint32 frames) {
    struct audio *audio = device->pUserData;
    if (device->type == ma_device_type_capture) heard_come(&audio->common, in, (size_t)frames * 2);
    else playing_go(&audio->common, out, (size_t)frames * 2);
}

/* A device that stops by itself was unplugged. */
static void on_note(const ma_device_notification *note) {
    struct audio *audio = note->pDevice->pUserData;
    if (note->type == ma_device_notification_type_stopped)
        ma_atomic_store_32(note->pDevice->type == ma_device_type_capture ? &audio->in_lost : &audio->out_lost, 1);
}

static void plain(char *out, size_t cap, const char *in) {
    size_t at = 0;
    for (; *in && at + 1 < cap; in++) out[at++] = (unsigned char)*in < 32 ? ' ' : *in;
    out[at] = 0;
}

/* The id as text, which stays the same from one start to the next. */
static void name_of(struct audio *audio, const ma_device_id *id, char *out, size_t cap) {
#ifdef _WIN32
    (void)audio;
    size_t at = 0;
    for (; at + 1 < cap && at < sizeof id->wasapi / sizeof *id->wasapi && id->wasapi[at]; at++)
        out[at] = id->wasapi[at] > 32 && id->wasapi[at] < 127 ? (char)id->wasapi[at] : '_';
    out[at] = 0;
#elif defined(__APPLE__)
    (void)audio;
    plain(out, cap, id->coreaudio);
#else
    plain(out, cap, audio->context.backend == ma_backend_pulseaudio ? id->pulse : "device");
#endif
}

static void look(struct audio *audio) {
    ma_device_info *outs = NULL, *ins = NULL;
    ma_uint32 out_count = 0, in_count = 0;
    if (ma_context_get_devices(&audio->context, &outs, &out_count, &ins, &in_count) != MA_SUCCESS) return;
    struct device *found = calloc(DEVICES, sizeof *found);
    ma_device_id *ids = calloc(DEVICES, sizeof *ids);
    int count = 0;
    for (int output = 0; found && ids && output < 2; output++) {
        ma_device_info *list = output ? outs : ins;
        ma_uint32 many = output ? out_count : in_count;
        for (ma_uint32 i = 0; i < many && count < DEVICES; i++, count++) {
            found[count].output = output;
            ids[count] = list[i].id;
            name_of(audio, &list[i].id, found[count].name, sizeof found[count].name);
            plain(found[count].label, sizeof found[count].label, list[i].name);
        }
    }
    if (found && ids) {
        lock_take(&audio->state);
        if (!audio->version || count != audio->device_count || memcmp(found, audio->devices, sizeof audio->devices)) {
            memcpy(audio->devices, found, sizeof audio->devices);
            memcpy(audio->ids, ids, sizeof audio->ids);
            audio->device_count = count;
            audio->version++;
        }
        lock_give(&audio->state);
    }
    free(found);
    free(ids);
}

static ma_thread_result MA_THREADCALL looking(void *data) {
    struct audio *audio = data;
    for (int waited = 0; !ma_atomic_load_32(&audio->over); waited += 50) {
        if (waited % LOOK_MS == 0) look(audio);
        ma_sleep(50);
    }
    return (ma_thread_result)0;
}

void bloodycord_audio_free(void *handle);

void *bloodycord_audio_new(void) {
    struct audio *audio = calloc(1, sizeof *audio);
    if (!audio) return NULL;
    ma_context_config config = ma_context_config_init();
    config.threadPriority = ma_thread_priority_realtime;
    config.pulse.pApplicationName = "Bloodycord";
    if (ma_context_init(NULL, 0, &config, &audio->context) != MA_SUCCESS) { free(audio); return NULL; }
    common_start(&audio->common);
    lock_init(&audio->state);
    if (ma_thread_create(&audio->looker, ma_thread_priority_normal, 0, looking, audio, NULL) != MA_SUCCESS) {
        ma_context_uninit(&audio->context);
        common_end(&audio->common);
        lock_end(&audio->state);
        free(audio);
        return NULL;
    }
    return audio;
}

/* With `state` taken. The device's thread ends here, so it must not need that lock. */
static void end_stream(struct audio *audio, int output) {
    int *has = output ? &audio->has_out : &audio->has_in;
    if (*has) ma_device_uninit(output ? &audio->out : &audio->in);
    *has = 0;
    queue_reset(&audio->common, output);
}

void bloodycord_audio_free(void *handle) {
    struct audio *audio = handle;
    ma_atomic_store_32(&audio->over, 1);
    ma_thread_wait(&audio->looker);
    lock_take(&audio->state);
    end_stream(audio, 0);
    end_stream(audio, 1);
    lock_give(&audio->state);
    ma_context_uninit(&audio->context);
    common_end(&audio->common);
    lock_end(&audio->state);
    memset(audio, 0, sizeof *audio);
    free(audio);
}

int32_t bloodycord_audio_ready(void *handle) { (void)handle; return 1; }

/* Opens a device in place of the one before. No name means the system's default, which it follows. */
int32_t bloodycord_audio_open(void *handle, int32_t output, const uint8_t *name, size_t len) {
    struct audio *audio = handle;
    ma_device_id id;
    int chosen = -1;
    lock_take(&audio->state);
    end_stream(audio, output);
    for (int i = 0; len && i < audio->device_count; i++)
        if (!audio->devices[i].output == !output && strlen(audio->devices[i].name) == len && !memcmp(audio->devices[i].name, name, len)) chosen = i;
    if (chosen >= 0) id = audio->ids[chosen];
    ma_device_config config = ma_device_config_init(output ? ma_device_type_playback : ma_device_type_capture);
    if (output) { config.playback.format = ma_format_s16; config.playback.channels = 2; config.playback.pDeviceID = chosen >= 0 ? &id : NULL; }
    else { config.capture.format = ma_format_s16; config.capture.channels = 2; config.capture.pDeviceID = chosen >= 0 ? &id : NULL; }
    config.sampleRate = 48000;
    config.periodSizeInMilliseconds = 10;
    config.periods = 3;
    config.dataCallback = on_sound;
    config.notificationCallback = on_note;
    config.pUserData = audio;
    config.wasapi.usage = ma_wasapi_usage_pro_audio;
    ma_device *device = output ? &audio->out : &audio->in;
    int good = (!len || chosen >= 0) && ma_device_init(&audio->context, &config, device) == MA_SUCCESS;
    if (good) {
        ma_atomic_store_32(output ? &audio->out_lost : &audio->in_lost, 0);
        *(output ? &audio->has_out : &audio->has_in) = 1;
        if (ma_device_start(device) != MA_SUCCESS) { end_stream(audio, output); good = 0; }
    }
    lock_give(&audio->state);
    return good ? 0 : -1;
}

void bloodycord_audio_stop(void *handle, int32_t output) {
    struct audio *audio = handle;
    lock_take(&audio->state);
    end_stream(audio, output);
    lock_give(&audio->state);
}

int32_t bloodycord_audio_state(void *handle, int32_t output) {
    struct audio *audio = handle;
    lock_take(&audio->state);
    int has = output ? audio->has_out : audio->has_in;
    lock_give(&audio->state);
    if (!has) return STREAM_OFF;
    return ma_atomic_load_32(output ? &audio->out_lost : &audio->in_lost) ? STREAM_LOST : STREAM_RUNNING;
}

uint32_t bloodycord_audio_version(void *handle) {
    struct audio *audio = handle;
    lock_take(&audio->state);
    uint32_t version = audio->version;
    lock_give(&audio->state);
    return version;
}

static int32_t list_devices(struct audio *audio, uint8_t *out, size_t cap) {
    lock_take(&audio->state);
    int32_t size = write_devices(audio->devices, audio->device_count, out, cap);
    lock_give(&audio->state);
    return size;
}
