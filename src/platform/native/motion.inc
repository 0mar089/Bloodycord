/* Moving pictures: GIF, APNG, animated WebP, the H.264 clips that stand for GIF links, and Lottie.
 * One frame is decoded at a time, so a long clip needs no more memory than a short one. */
enum motion_kind { MOVE_GIF, MOVE_APNG, MOVE_WEBP, MOVE_CLIP, MOVE_LOTTIE };

struct motion {
    enum motion_kind kind;
    uint8_t *data;
    size_t len, at, start;
    uint32_t w, h;           /* the picture's own size */
    uint32_t tw, th;         /* the size that is handed out */
    uint8_t *canvas, *saved; /* the frame so far, and what "restore previous" brings back */
    uint32_t x, y, fw, fh;   /* the last frame's place */
    uint8_t dispose;
    struct gif gif;
    void *decoder;
    int last_ms;
    uint32_t plays, played;  /* how often the file says that it plays, 0 for always, and how often it did */
};

/* A wait that never ends in practice: the last frame of a picture that played as often as it says. */
#define HOLD_MS 0xffffffffu

#define SHORTEST_MS 20u
#define USUAL_MS 100u

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

/* Applies what the last frame asked for before the next one is drawn. */
static void settle(struct motion *m) {
    if (m->dispose == 2) {
        for (uint32_t y = 0; y < m->fh; y++) memset(m->canvas + ((size_t)(m->y + y) * m->w + m->x) * 4, 0, (size_t)m->fw * 4);
    } else if (m->dispose == 3 && m->saved) memcpy(m->canvas, m->saved, (size_t)m->w * m->h * 4);
}

static bool keep_canvas(struct motion *m) {
    size_t size = (size_t)m->w * m->h * 4;
    if (!m->saved && !(m->saved = malloc(size))) return false;
    memcpy(m->saved, m->canvas, size);
    return true;
}

static void restart(struct motion *m) {
    m->at = m->start;
    m->dispose = 0;
    memset(m->canvas, 0, (size_t)m->w * m->h * 4);
}

/* At the end of the file. Returns whether the picture stays at its last frame. */
static bool played_out(struct motion *m) {
    if (m->plays && m->played + 1 >= m->plays) return true;
    m->played++;
    return false;
}

/* Browsers treat a wait of 10 ms or less as "not set". */
static uint32_t usual_wait(uint32_t ms) { return ms <= 10 ? USUAL_MS : ms; }

static uint32_t next_gif(struct motion *m) {
    for (int turn = 0; turn < 2; turn++) {
        struct gif look = m->gif;
        look.at = m->at;
        if (!gif_next(m->data, m->len, &look, NULL)) { if (played_out(m)) return HOLD_MS; restart(m); continue; }
        settle(m);
        if (look.dispose == 3 && !keep_canvas(m)) return 0;
        struct gif g = m->gif;
        g.at = m->at;
        if (!gif_next(m->data, m->len, &g, m->canvas)) return 0;
        m->at = g.at;
        m->x = g.x; m->y = g.y; m->fw = g.fw; m->fh = g.fh;
        m->dispose = g.dispose;
        return usual_wait(g.wait);
    }
    return 0;
}

#ifdef __linux__
#include <dlfcn.h>
#include <pthread.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <webp/demux.h>

static uint32_t crc_table[256];
static pthread_once_t crc_once = PTHREAD_ONCE_INIT;
static void crc_fill(void) {
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xedb88320u & -(c & 1));
        crc_table[i] = c;
    }
}

static uint32_t crc_of(const uint8_t *p, size_t n) {
    pthread_once(&crc_once, crc_fill);
    uint32_t c = 0xffffffffu;
    for (size_t i = 0; i < n; i++) c = c >> 8 ^ crc_table[(c ^ p[i]) & 255];
    return ~c;
}

static uint8_t *put_chunk(uint8_t *to, const char *type, const uint8_t *body, size_t n) {
    for (int i = 0; i < 4; i++) to[i] = (uint8_t)(n >> (24 - 8 * i));
    memcpy(to + 4, type, 4);
    if (n) memcpy(to + 8, body, n);
    uint32_t c = crc_of(to + 4, n + 4);
    for (int i = 0; i < 4; i++) to[8 + n + i] = (uint8_t)(c >> (24 - 8 * i));
    return to + n + 12;
}

/* Each frame becomes a PNG of its own, so that libpng does the decoding. */
static uint32_t next_apng(struct motion *m) {
    const uint8_t *d = m->data;
    for (int turn = 0; turn < 2; turn++) {
        size_t at = m->at;
        const uint8_t *control = NULL;
        while (at + 12 <= m->len) {
            size_t n = be32(d + at);
            if (n > m->len - at - 12) break;
            if (memcmp(d + at + 4, "fcTL", 4) == 0 && n >= 26) { control = d + at + 8; at += n + 12; break; }
            at += n + 12;
        }
        if (!control) { if (played_out(m)) return HOLD_MS; restart(m); continue; }
        uint32_t fw = be32(control + 4), fh = be32(control + 8), x = be32(control + 12), y = be32(control + 16);
        if (fw == 0 || fh == 0 || fw > m->w || fh > m->h || x > m->w - fw || y > m->h - fh) return 0;
        size_t room = 128 + 33;
        for (size_t c = 33; c + 12 <= m->len;) {
            size_t n = be32(d + c);
            if (n > m->len - c - 12 || memcmp(d + c + 4, "IDAT", 4) == 0) break;
            if (memcmp(d + c + 4, "PLTE", 4) == 0 || memcmp(d + c + 4, "tRNS", 4) == 0) room += n + 12;
            c += n + 12;
        }
        for (size_t c = at; c + 12 <= m->len;) {
            size_t n = be32(d + c);
            if (n > m->len - c - 12 || memcmp(d + c + 4, "fcTL", 4) == 0) break;
            room += n + 12;
            c += n + 12;
        }
        uint8_t *file = malloc(room);
        if (!file) return 0;
        uint8_t head[13], *to = file + 8;
        memcpy(file, d, 8);
        memcpy(head, d + 16, 13);
        for (int i = 0; i < 4; i++) { head[i] = (uint8_t)(fw >> (24 - 8 * i)); head[4 + i] = (uint8_t)(fh >> (24 - 8 * i)); }
        to = put_chunk(to, "IHDR", head, 13);
        for (size_t c = 33; c + 12 <= m->len;) {
            size_t n = be32(d + c);
            if (n > m->len - c - 12 || memcmp(d + c + 4, "IDAT", 4) == 0) break;
            if (memcmp(d + c + 4, "PLTE", 4) == 0 || memcmp(d + c + 4, "tRNS", 4) == 0) to = put_chunk(to, (const char *)d + c + 4, d + c + 8, n);
            c += n + 12;
        }
        bool any = false;
        while (at + 12 <= m->len) {
            size_t n = be32(d + at);
            if (n > m->len - at - 12 || memcmp(d + at + 4, "fcTL", 4) == 0) break;
            if (memcmp(d + at + 4, "IDAT", 4) == 0) { to = put_chunk(to, "IDAT", d + at + 8, n); any = true; }
            else if (memcmp(d + at + 4, "fdAT", 4) == 0 && n >= 4) { to = put_chunk(to, "IDAT", d + at + 12, n - 4); any = true; }
            at += n + 12;
        }
        to = put_chunk(to, "IEND", NULL, 0);
        struct picture part = { 0 };
        bool good = any && read_png(file, (size_t)(to - file), &part);
        free(file);
        if (!good) return 0;
        settle(m);
        /* APNG numbers its disposals 0 to 2 where GIF uses 1 to 3. */
        uint8_t dispose = control[24] == 1 ? 2 : control[24] == 2 ? 3 : 0;
        if (dispose == 3 && !keep_canvas(m)) { free(part.rgba); return 0; }
        for (uint32_t r = 0; r < fh; r++) {
            uint8_t *to_row = m->canvas + ((size_t)(y + r) * m->w + x) * 4;
            const uint8_t *from = part.rgba + (size_t)r * fw * 4;
            if (control[25] == 0) { memcpy(to_row, from, (size_t)fw * 4); continue; }
            for (uint32_t i = 0; i < fw; i++, to_row += 4, from += 4) {
                uint32_t a = from[3], under = to_row[3] * (255 - a) / 255, all = a + under;
                if (a == 0) continue;
                for (int k = 0; k < 3; k++) to_row[k] = (uint8_t)((from[k] * a + to_row[k] * under) / all);
                to_row[3] = (uint8_t)all;
            }
        }
        free(part.rgba);
        m->x = x; m->y = y; m->fw = fw; m->fh = fh;
        m->dispose = dispose;
        m->at = at;
        uint32_t top = (uint32_t)control[20] << 8 | control[21], under = (uint32_t)control[22] << 8 | control[23];
        return usual_wait(top * 1000 / (under ? under : 100));
    }
    return 0;
}

static uint32_t next_webp(struct motion *m) {
    WebPAnimDecoder *w = m->decoder;
    if (!WebPAnimDecoderHasMoreFrames(w)) { if (played_out(m)) return HOLD_MS; WebPAnimDecoderReset(w); m->last_ms = 0; }
    uint8_t *frame = NULL;
    int until = 0;
    if (!WebPAnimDecoderGetNext(w, &frame, &until)) return 0;
    memcpy(m->canvas, frame, (size_t)m->w * m->h * 4);
    int wait = until - m->last_ms;
    m->last_ms = until;
    return usual_wait(wait > 0 ? (uint32_t)wait : 0);
}

/* FFmpeg brings more than a hundred libraries, so it is used when the system has it and is never required.
 * The names carry the version whose structures this file was compiled with. */
#define NAME_OF(lib, major) NAME_OF_(lib, major)
#define NAME_OF_(lib, major) lib ".so." #major
#define FORMAT_CALLS X(avformat_open_input) X(avformat_close_input) X(avformat_alloc_context) X(av_find_input_format) X(av_seek_frame) X(av_read_frame) X(avio_alloc_context) X(avio_context_free)
#define CODEC_CALLS X(av_packet_alloc) X(av_packet_free) X(av_packet_unref) X(avcodec_free_context) X(avcodec_find_decoder) X(avcodec_alloc_context3) X(avcodec_parameters_to_context) X(avcodec_open2) X(avcodec_receive_frame) X(avcodec_send_packet) X(avcodec_flush_buffers)
#define UTIL_CALLS X(av_malloc) X(av_free) X(av_freep) X(av_frame_alloc) X(av_frame_free) X(av_frame_unref) X(av_log_set_level)
static struct {
#define X(n) __typeof__(&n) n;
    FORMAT_CALLS CODEC_CALLS UTIL_CALLS
#undef X
} av;
static pthread_once_t av_once = PTHREAD_ONCE_INIT;
static bool av_ready;

static void av_load(void) {
    /* Each one needs the ones before it, which may be the copies that travel with the app. */
    void *util = dlopen(NAME_OF("libavutil", LIBAVUTIL_VERSION_MAJOR), RTLD_NOW | RTLD_LOCAL);
    void *codec = dlopen(NAME_OF("libavcodec", LIBAVCODEC_VERSION_MAJOR), RTLD_NOW | RTLD_LOCAL);
    void *format = dlopen(NAME_OF("libavformat", LIBAVFORMAT_VERSION_MAJOR), RTLD_NOW | RTLD_LOCAL);
    if (!format || !codec || !util) return;
    bool good = true;
#define X(n) good = good && (*(void **)&av.n = dlsym(from, #n)) != NULL;
    void *from = format;
    FORMAT_CALLS
    from = codec;
    CODEC_CALLS
    from = util;
    UTIL_CALLS
#undef X
    if (good) av.av_log_set_level(AV_LOG_QUIET);
    av_ready = good;
}

struct clip { AVFormatContext *file; AVCodecContext *codec; AVPacket *packet; AVFrame *frame; int stream; bool drained; };

static int clip_read(void *from, uint8_t *to, int n) {
    struct motion *m = from;
    size_t left = m->len - m->at;
    if (left == 0) return AVERROR_EOF;
    size_t take = left < (size_t)n ? left : (size_t)n;
    memcpy(to, m->data + m->at, take);
    m->at += take;
    return (int)take;
}

static int64_t clip_seek(void *from, int64_t to, int how) {
    struct motion *m = from;
    if (how == AVSEEK_SIZE) return (int64_t)m->len;
    int64_t base = how == SEEK_CUR ? (int64_t)m->at : how == SEEK_END ? (int64_t)m->len : 0;
    if (base + to < 0 || base + to > (int64_t)m->len) return -1;
    m->at = (size_t)(base + to);
    return base + to;
}

static void clip_close(struct clip *c) {
    if (!c) return;
    av.av_frame_free(&c->frame);
    av.av_packet_free(&c->packet);
    av.avcodec_free_context(&c->codec);
    if (c->file) {
        AVIOContext *io = c->file->pb;
        av.avformat_close_input(&c->file);
        if (io) { av.av_freep(&io->buffer); av.avio_context_free(&io); }
    }
    free(c);
}

/* Only MP4 with H.264, which is all that Discord sends for GIF links. */
static struct clip *clip_open(struct motion *m) {
    pthread_once(&av_once, av_load);
    if (!av_ready) return NULL;
    struct clip *c = calloc(1, sizeof *c);
    if (!c) return NULL;
    uint8_t *buffer = av.av_malloc(32768);
    AVIOContext *io = buffer ? av.avio_alloc_context(buffer, 32768, 0, m, clip_read, NULL, clip_seek) : NULL;
    if (!io || !(c->file = av.avformat_alloc_context())) {
        if (io) av.avio_context_free(&io);
        av.av_free(buffer);
        clip_close(c);
        return NULL;
    }
    c->file->pb = io;
    c->file->flags |= AVFMT_FLAG_CUSTOM_IO;
    if (av.avformat_open_input(&c->file, NULL, av.av_find_input_format("mov"), NULL) < 0) {
        /* A failed open frees the context but not the reader. */
        av.av_freep(&io->buffer);
        av.avio_context_free(&io);
        c->file = NULL;
        clip_close(c);
        return NULL;
    }
    c->stream = -1;
    for (unsigned i = 0; i < c->file->nb_streams; i++) {
        AVCodecParameters *p = c->file->streams[i]->codecpar;
        if (c->stream < 0 && p->codec_id == AV_CODEC_ID_H264 && p->width > 0 && p->height > 0 && fits((uint32_t)p->width, (uint32_t)p->height)) c->stream = (int)i;
        else c->file->streams[i]->discard = AVDISCARD_ALL;
    }
    const AVCodec *how = av.avcodec_find_decoder(AV_CODEC_ID_H264);
    if (c->stream < 0 || !how || !(c->codec = av.avcodec_alloc_context3(how)) || !(c->packet = av.av_packet_alloc()) || !(c->frame = av.av_frame_alloc())) { clip_close(c); return NULL; }
    AVCodecParameters *p = c->file->streams[c->stream]->codecpar;
    c->codec->thread_count = 1;
    c->codec->max_pixels = MAX_PIXELS;
    if (av.avcodec_parameters_to_context(c->codec, p) < 0 || av.avcodec_open2(c->codec, how, NULL) < 0) { clip_close(c); return NULL; }
    m->w = (uint32_t)p->width;
    m->h = (uint32_t)p->height;
    return c;
}

static uint8_t bound(int v) { return v < 0 ? 0 : v > 255 ? 255 : (uint8_t)v; }

static uint32_t next_clip(struct motion *m) {
    struct clip *c = m->decoder;
    AVStream *s = c->file->streams[c->stream];
    bool again = false;
    for (;;) {
        int got = av.avcodec_receive_frame(c->codec, c->frame);
        if (got == 0) break;
        if (got == AVERROR_EOF) {
            if (again || av.av_seek_frame(c->file, c->stream, s->start_time == AV_NOPTS_VALUE ? 0 : s->start_time, AVSEEK_FLAG_BACKWARD) < 0) return 0;
            av.avcodec_flush_buffers(c->codec);
            c->drained = false;
            again = true;
        } else if (got != AVERROR(EAGAIN)) return 0;
        if (c->drained) return 0;
        int read = av.av_read_frame(c->file, c->packet);
        if (read < 0) { c->drained = true; if (av.avcodec_send_packet(c->codec, NULL) < 0) return 0; continue; }
        int sent = c->packet->stream_index == c->stream ? av.avcodec_send_packet(c->codec, c->packet) : 0;
        av.av_packet_unref(c->packet);
        if (sent < 0 && sent != AVERROR_INVALIDDATA) return 0;
    }
    AVFrame *f = c->frame;
    if (f->width != (int)m->w || f->height != (int)m->h || (f->format != AV_PIX_FMT_YUV420P && f->format != AV_PIX_FMT_YUVJ420P)) return 0;
    bool full = f->format == AV_PIX_FMT_YUVJ420P || f->color_range == AVCOL_RANGE_JPEG;
    bool wide = f->colorspace == AVCOL_SPC_BT709 || (f->colorspace == AVCOL_SPC_UNSPECIFIED && m->h >= 720);
    /* 16.16 fixed point. */
    int gain = full ? 65536 : 76309, low = full ? 0 : 16;
    double span = full ? 1.0 : 255.0 / 224.0, kr = wide ? 0.2126 : 0.299, kb = wide ? 0.0722 : 0.114, kg = 1 - kr - kb;
    int rv = (int)(2 * (1 - kr) * span * 65536), bu = (int)(2 * (1 - kb) * span * 65536);
    int gv = (int)(2 * (1 - kr) * kr / kg * span * 65536), gu = (int)(2 * (1 - kb) * kb / kg * span * 65536);
    for (uint32_t y = 0; y < m->h; y++) {
        const uint8_t *ly = f->data[0] + (ptrdiff_t)y * f->linesize[0], *lu = f->data[1] + (ptrdiff_t)(y / 2) * f->linesize[1], *lv = f->data[2] + (ptrdiff_t)(y / 2) * f->linesize[2];
        uint8_t *to = m->canvas + (size_t)y * m->w * 4;
        for (uint32_t x = 0; x < m->w; x++, to += 4) {
            int base = (ly[x] - low) * gain + 32768, u = lu[x / 2] - 128, v = lv[x / 2] - 128;
            to[0] = bound((base + v * rv) >> 16);
            to[1] = bound((base - u * gu - v * gv) >> 16);
            to[2] = bound((base + u * bu) >> 16);
            to[3] = 255;
        }
    }
    double ms = (double)f->duration * av_q2d(s->time_base) * 1000;
    if (ms <= 0 && s->avg_frame_rate.num > 0) ms = 1000 * av_q2d(av_inv_q(s->avg_frame_rate));
    av.av_frame_unref(f);
    return ms > 0 && ms < 60000 ? (uint32_t)(ms + 0.5) : USUAL_MS;
}

/* rlottie is opened by name, so the program also starts without it. */
static struct {
    void *(*open)(const char *, const char *, const char *);
    void (*close)(void *);
    void (*size)(const void *, size_t *, size_t *);
    size_t (*frames)(const void *);
    double (*rate)(const void *);
    void (*draw)(void *, size_t, uint32_t *, size_t, size_t, size_t);
} rl;

static pthread_once_t rl_once = PTHREAD_ONCE_INIT;
static bool rl_ready;

static void rl_load(void) {
    void *lib = dlopen("librlottie.so.0", RTLD_NOW | RTLD_LOCAL);
    if (!lib) return;
    *(void **)&rl.open = dlsym(lib, "lottie_animation_from_data");
    *(void **)&rl.close = dlsym(lib, "lottie_animation_destroy");
    *(void **)&rl.size = dlsym(lib, "lottie_animation_get_size");
    *(void **)&rl.frames = dlsym(lib, "lottie_animation_get_totalframe");
    *(void **)&rl.rate = dlsym(lib, "lottie_animation_get_framerate");
    *(void **)&rl.draw = dlsym(lib, "lottie_animation_render");
    rl_ready = rl.open && rl.close && rl.size && rl.frames && rl.rate && rl.draw;
}

/* Vectors are drawn at the final size, 30 times a second at most. */
static uint32_t next_lottie(struct motion *m) {
    size_t frames = rl.frames(m->decoder);
    double rate = rl.rate(m->decoder);
    if (frames == 0 || !(rate > 0)) return 0;
    size_t step = rate > 45 ? (size_t)(rate / 30 + 0.5) : 1;
    if (m->at >= frames) m->at = 0;
    memset(m->canvas, 0, (size_t)m->w * m->h * 4);
    rl.draw(m->decoder, m->at, (uint32_t *)(void *)m->canvas, m->w, m->h, (size_t)m->w * 4);
    m->at += step;
    /* From premultiplied BGRA to straight RGBA. */
    for (size_t i = 0; i < (size_t)m->w * m->h; i++) {
        uint8_t *p = m->canvas + i * 4, a = p[3], b = p[0];
        if (a == 0) { memset(p, 0, 4); continue; }
        p[0] = bound(p[2] * 255 / a);
        p[1] = bound(p[1] * 255 / a);
        p[2] = bound(b * 255 / a);
    }
    double wait = 1000.0 * (double)step / rate;
    return wait < 60000 ? (uint32_t)(wait + 0.5) : USUAL_MS;
}
#endif

void bloodycord_motion_close(void *image) {
    struct motion *m = image;
    if (!m) return;
#ifdef __linux__
    if (m->kind == MOVE_WEBP && m->decoder) WebPAnimDecoderDelete(m->decoder);
    if (m->kind == MOVE_CLIP) clip_close(m->decoder);
    if (m->kind == MOVE_LOTTIE && m->decoder) rl.close(m->decoder);
#endif
    free(m->canvas);
    free(m->saved);
    free(m->data);
    free(m);
}

/* The loop count stands in a block of its own before the first frame. Without it a GIF plays once. */
static uint32_t gif_plays(const uint8_t *d, size_t len, size_t at) {
    while (at + 2 < len && d[at] == 0x21) {
        bool loop = d[at + 1] == 0xff && at + 19 <= len && d[at + 2] == 11 && memcmp(d + at + 3, "NETSCAPE2.0", 11) == 0 && d[at + 14] >= 3 && d[at + 15] == 1;
        if (loop) {
            uint32_t more = d[at + 16] | (uint32_t)d[at + 17] << 8;
            return more ? more + 1 : 0;
        }
        at += 2;
        while (at < len && d[at]) at += (size_t)d[at] + 1;
        at++;
    }
    return 1;
}

/* From the first frame again. A clip goes on from where it is, because finding its start costs more than a frame. */
void bloodycord_motion_rewind(void *image) {
    struct motion *m = image;
    m->played = 0;
#ifdef __linux__
    if (m->kind == MOVE_CLIP) return;
    if (m->kind == MOVE_WEBP) { WebPAnimDecoderReset(m->decoder); m->last_ms = 0; return; }
#endif
    restart(m);
}

static bool begin(struct motion *m, uint32_t most) {
    const uint8_t *d = m->data;
    size_t len = m->len;
    if (memcmp(d, "GIF8", 4) == 0) {
        m->kind = MOVE_GIF;
        if (!gif_open(d, len, &m->gif)) return false;
        m->w = m->gif.w;
        m->h = m->gif.h;
        m->at = m->start = m->gif.at;
        m->plays = gif_plays(d, len, m->gif.at);
        struct gif look = m->gif;
        return gif_next(d, len, &look, NULL) && gif_next(d, len, &look, NULL);
    }
#ifdef __linux__
    if (memcmp(d, "\x89PNG", 4) == 0) {
        m->kind = MOVE_APNG;
        if (len < 45 || memcmp(d + 12, "IHDR", 4) != 0) return false;
        m->w = be32(d + 16);
        m->h = be32(d + 20);
        m->at = m->start = 33;
        for (size_t at = 33; at + 12 <= len;) {
            size_t n = be32(d + at);
            if (n > len - at - 12 || memcmp(d + at + 4, "IDAT", 4) == 0) return false;
            if (memcmp(d + at + 4, "acTL", 4) == 0 && n >= 8) { m->plays = be32(d + at + 12); return be32(d + at + 8) > 1; }
            at += n + 12;
        }
        return false;
    }
    if (memcmp(d, "RIFF", 4) == 0 && memcmp(d + 8, "WEBP", 4) == 0) {
        m->kind = MOVE_WEBP;
        WebPBitstreamFeatures f;
        if (WebPGetFeatures(d, len, &f) != VP8_STATUS_OK || !f.has_animation || !fits((uint32_t)f.width, (uint32_t)f.height)) return false;
        WebPAnimDecoderOptions how;
        if (!WebPAnimDecoderOptionsInit(&how)) return false;
        how.color_mode = MODE_RGBA;
        how.use_threads = 0;
        WebPData bytes = { d, len };
        if (!(m->decoder = WebPAnimDecoderNew(&bytes, &how))) return false;
        WebPAnimInfo info;
        if (!WebPAnimDecoderGetInfo(m->decoder, &info) || info.frame_count < 2) return false;
        m->w = info.canvas_width;
        m->h = info.canvas_height;
        m->plays = info.loop_count;
        return true;
    }
    if (memcmp(d + 4, "ftyp", 4) == 0) {
        m->kind = MOVE_CLIP;
        return (m->decoder = clip_open(m)) != NULL;
    }
    if (d[0] == '{') {
        m->kind = MOVE_LOTTIE;
        pthread_once(&rl_once, rl_load);
        /* An empty key keeps rlottie from caching every sticker for good. */
        if (!rl_ready || !(m->decoder = rl.open((const char *)d, "", ""))) return false;
        size_t w = 0, h = 0;
        rl.size(m->decoder, &w, &h);
        if (w == 0 || h == 0 || w > MAX_SIDE || h > MAX_SIDE) return false;
        size_t side = w > h ? w : h;
        m->w = (uint32_t)(w * most / side);
        m->h = (uint32_t)(h * most / side);
        return m->w > 0 && m->h > 0;
    }
#endif
    (void)most;
    return false;
}

/* NULL when the file has a single picture or can't be read. */
void *bloodycord_motion_open(const uint8_t *data, size_t len, uint32_t most, uint32_t *w, uint32_t *h) {
    *w = *h = 0;
    if (len < 16 || most == 0 || most > MAX_SIDE) return NULL;
    struct motion *m = calloc(1, sizeof *m);
    /* The closing zero is for the JSON reader. */
    if (!m || !(m->data = malloc(len + 1))) { free(m); return NULL; }
    memcpy(m->data, data, len);
    m->data[len] = 0;
    m->len = len;
    if (!begin(m, most) || !fits(m->w, m->h) || !(m->canvas = calloc((size_t)m->w * m->h, 4))) { bloodycord_motion_close(m); return NULL; }
    uint32_t side = m->w > m->h ? m->w : m->h;
    m->tw = m->w;
    m->th = m->h;
    if (side > most) {
        m->tw = (uint32_t)((uint64_t)m->w * most / side);
        m->th = (uint32_t)((uint64_t)m->h * most / side);
        if (!m->tw) m->tw = 1;
        if (!m->th) m->th = 1;
    }
    *w = m->tw;
    *h = m->th;
    return m;
}

/* Writes the next frame to `out` and returns how many milliseconds it stays. 0 means that it can't go on. */
uint32_t bloodycord_motion_next(void *image, uint8_t *out, size_t cap) {
    struct motion *m = image;
    if (cap < (size_t)m->tw * m->th * 4) return 0;
    uint32_t wait = 0;
    switch (m->kind) {
        case MOVE_GIF: wait = next_gif(m); break;
#ifdef __linux__
        case MOVE_APNG: wait = next_apng(m); break;
        case MOVE_WEBP: wait = next_webp(m); break;
        case MOVE_CLIP: wait = next_clip(m); break;
        case MOVE_LOTTIE: wait = next_lottie(m); break;
#else
        default: break;
#endif
    }
    if (wait == 0) return 0;
    if (m->tw == m->w && m->th == m->h) memcpy(out, m->canvas, (size_t)m->w * m->h * 4);
    else {
        struct picture p = { m->w, m->h, malloc((size_t)m->w * m->h * 4) };
        if (!p.rgba) return 0;
        memcpy(p.rgba, m->canvas, (size_t)m->w * m->h * 4);
        if (!shrink(&p, m->tw, m->th)) { free(p.rgba); return 0; }
        memcpy(out, p.rgba, (size_t)m->tw * m->th * 4);
        free(p.rgba);
    }
    return wait < SHORTEST_MS ? SHORTEST_MS : wait;
}
