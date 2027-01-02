/* Decodes PNG, JPEG, WebP and the first frame of GIF into RGBA, scaled down to the size on screen.
 * The bytes come from the network, so every size is checked before memory is reserved. */
#include <math.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets.h"

#define MAX_SIDE 16384u
#define MAX_PIXELS (64u * 1024u * 1024u)

struct picture { uint32_t w, h; uint8_t *rgba; };

static bool fits(uint32_t w, uint32_t h) { return w > 0 && h > 0 && w <= MAX_SIDE && h <= MAX_SIDE && (uint64_t)w * h <= MAX_PIXELS; }

#if defined(__linux__) || defined(_WIN32) || defined(__APPLE__)
#include <jpeglib.h>
#include <png.h>
#include <webp/decode.h>

static bool read_png(const uint8_t *data, size_t len, struct picture *p) {
    png_image image = { .version = PNG_IMAGE_VERSION };
    if (!png_image_begin_read_from_memory(&image, data, len)) return false;
    if (!fits(image.width, image.height)) { png_image_free(&image); return false; }
    image.format = PNG_FORMAT_RGBA;
    p->w = image.width;
    p->h = image.height;
    p->rgba = malloc(PNG_IMAGE_SIZE(image));
    if (!p->rgba) { png_image_free(&image); return false; }
    if (png_image_finish_read(&image, NULL, p->rgba, 0, NULL)) return true;
    free(p->rgba);
    p->rgba = NULL;
    return false;
}

struct jpeg_trap { struct jpeg_error_mgr base; jmp_buf back; };
static void jpeg_fail(j_common_ptr c) { longjmp(((struct jpeg_trap *)c->err)->back, 1); }
static void jpeg_quiet(j_common_ptr c, int level) { (void)c; (void)level; }

static bool read_jpeg(const uint8_t *data, size_t len, uint32_t most, struct picture *p) {
    struct jpeg_decompress_struct c;
    struct jpeg_trap trap;
    c.err = jpeg_std_error(&trap.base);
    trap.base.error_exit = jpeg_fail;
    trap.base.emit_message = jpeg_quiet;
    uint8_t *volatile pixels = NULL;
    if (setjmp(trap.back)) {
        jpeg_destroy_decompress(&c);
        free(pixels);
        return false;
    }
    jpeg_create_decompress(&c);
    jpeg_mem_src(&c, data, (unsigned long)len);
    jpeg_read_header(&c, TRUE);
    if (!fits(c.image_width, c.image_height)) longjmp(trap.back, 1);
    if (c.jpeg_color_space == JCS_CMYK || c.jpeg_color_space == JCS_YCCK) longjmp(trap.back, 1);
    /* The decoder can halve large photos for almost nothing. */
    c.scale_num = 1;
    c.scale_denom = 1;
    uint32_t side = c.image_width > c.image_height ? c.image_width : c.image_height;
    while (c.scale_denom < 8 && side / (c.scale_denom * 2) >= most) c.scale_denom *= 2;
    c.out_color_space = JCS_EXT_RGBA;
    jpeg_start_decompress(&c);
    uint32_t w = c.output_width, h = c.output_height;
    if (!fits(w, h) || !(pixels = malloc((size_t)w * h * 4))) longjmp(trap.back, 1);
    while (c.output_scanline < h) {
        JSAMPROW row = pixels + (size_t)c.output_scanline * w * 4;
        jpeg_read_scanlines(&c, &row, 1);
    }
    jpeg_finish_decompress(&c);
    jpeg_destroy_decompress(&c);
    p->w = w;
    p->h = h;
    p->rgba = pixels;
    return true;
}

/* An animated file only decodes through the demuxer, so its first frame is found by hand. */
static bool read_webp(const uint8_t *data, size_t len, struct picture *p) {
    WebPBitstreamFeatures f;
    if (WebPGetFeatures(data, len, &f) != VP8_STATUS_OK || !fits((uint32_t)f.width, (uint32_t)f.height)) return false;
    if (f.has_animation) {
        size_t at = 12;
        while (at + 8 <= len) {
            size_t size = (size_t)data[at + 4] | (size_t)data[at + 5] << 8 | (size_t)data[at + 6] << 16 | (size_t)data[at + 7] << 24;
            if (size > len - at - 8) return false;
            if (memcmp(data + at, "ANMF", 4) == 0) {
                if (size < 16 + 8) return false;
                /* The frame's chunks need a container of their own. */
                size_t inner = size - 16, whole = inner + 12;
                const uint8_t *body = data + at + 8 + 16;
                bool alpha = memcmp(body, "ALPH", 4) == 0;
                size_t head = alpha ? 30 : 12;
                uint8_t *copy = malloc(head + inner);
                if (!copy) return false;
                whole = head + inner - 8;
                memcpy(copy, "RIFF", 4);
                for (int i = 0; i < 4; i++) copy[4 + i] = (uint8_t)(whole >> (8 * i));
                memcpy(copy + 8, "WEBP", 4);
                if (alpha) {
                    memcpy(copy + 12, "VP8X\x0a\0\0\0\x10\0\0\0", 12);
                    memcpy(copy + 24, data + at + 8 + 6, 6);
                }
                memcpy(copy + head, body, inner);
                int w = 0, h = 0;
                uint8_t *raw = NULL;
                if (WebPGetInfo(copy, head + inner, &w, &h) && fits((uint32_t)w, (uint32_t)h) && (raw = malloc((size_t)w * h * 4)) &&
                    !WebPDecodeRGBAInto(copy, head + inner, raw, (size_t)w * h * 4, w * 4)) {
                    free(raw);
                    raw = NULL;
                }
                free(copy);
                p->w = (uint32_t)w;
                p->h = (uint32_t)h;
                p->rgba = raw;
                return raw != NULL;
            }
            at += 8 + size + (size & 1);
        }
        return false;
    }
    p->w = (uint32_t)f.width;
    p->h = (uint32_t)f.height;
    p->rgba = malloc((size_t)p->w * p->h * 4);
    if (!p->rgba) return false;
    if (WebPDecodeRGBAInto(data, len, p->rgba, (size_t)p->w * p->h * 4, (int)p->w * 4)) return true;
    free(p->rgba);
    p->rgba = NULL;
    return false;
}
#else
static bool read_png(const uint8_t *data, size_t len, struct picture *p) { (void)data; (void)len; (void)p; return false; }
static bool read_jpeg(const uint8_t *data, size_t len, uint32_t most, struct picture *p) { (void)data; (void)len; (void)most; (void)p; return false; }
static bool read_webp(const uint8_t *data, size_t len, struct picture *p) { (void)data; (void)len; (void)p; return false; }
#endif

struct gif { size_t at, start; uint32_t w, h, count; const uint8_t *colors; uint32_t x, y, fw, fh, wait; uint8_t dispose; };

/* Reads the header. `g->at` is left at the first block. */
static bool gif_open(const uint8_t *d, size_t len, struct gif *g) {
    memset(g, 0, sizeof *g);
    if (len < 13) return false;
    g->w = d[6] | d[7] << 8;
    g->h = d[8] | d[9] << 8;
    if (!fits(g->w, g->h)) return false;
    g->at = 13;
    if (d[10] & 0x80) {
        g->count = 2u << (d[10] & 7);
        if (g->at + g->count * 3 > len) return false;
        g->colors = d + g->at;
        g->at += g->count * 3;
    }
    g->start = g->at;
    return true;
}

/* Draws the next frame over `out`, which holds w * h RGBA pixels. Without `out` the frame is only skipped. */
static bool gif_next(const uint8_t *d, size_t len, struct gif *g, uint8_t *out) {
    size_t at = g->at;
    const uint8_t *colors = g->colors;
    uint32_t count = g->count, w = g->w, h = g->h;
    int clear = -1;
    g->wait = 0;
    g->dispose = 0;
    while (at < len) {
        uint8_t kind = d[at++];
        if (kind == 0x21) {
            if (at + 1 > len) return false;
            uint8_t label = d[at++];
            if (label == 0xf9 && at + 5 <= len) {
                clear = d[at + 1] & 1 ? d[at + 4] : -1;
                g->dispose = d[at + 1] >> 2 & 7;
                g->wait = (uint32_t)(d[at + 2] | d[at + 3] << 8) * 10;
            }
            while (at < len && d[at]) at += (size_t)d[at] + 1;
            at++;
        } else if (kind == 0x2c) {
            break;
        } else return false;
    }
    if (at + 10 > len) return false;
    uint32_t x0 = d[at] | d[at + 1] << 8, y0 = d[at + 2] | d[at + 3] << 8, fw = d[at + 4] | d[at + 5] << 8, fh = d[at + 6] | d[at + 7] << 8;
    uint8_t flags = d[at + 8];
    at += 9;
    if (flags & 0x80) {
        count = 2u << (flags & 7);
        if (at + count * 3 > len) return false;
        colors = d + at;
        at += count * 3;
    }
    if (!colors || at >= len || fw == 0 || fh == 0 || x0 + fw > w || y0 + fh > h) return false;
    g->x = x0; g->y = y0; g->fw = fw; g->fh = fh;
    uint32_t root = d[at++];
    if (root < 2 || root > 8) return false;
    size_t end = at;
    while (end < len && d[end]) end += (size_t)d[end] + 1;
    g->at = end + 1;
    if (!out) return true;
    static const uint8_t first[4] = { 0, 4, 2, 1 }, step[4] = { 8, 8, 4, 2 };
    uint16_t before[4096];
    uint8_t last[4096], stack[4097];
    uint32_t wipe = 1u << root, next = wipe + 2, bits = root + 1, hold = 0, have = 0, block = 0, x = 0, y = 0, pass = 0;
    int previous = -1;
    uint8_t head = 0;
    for (uint32_t i = 0; i < wipe; i++) { before[i] = 0xffff; last[i] = (uint8_t)i; }
    bool more = true;
    while (more) {
        while (have < bits) {
            if (block == 0) {
                if (at >= len || d[at] == 0) { more = false; break; }
                block = d[at++];
            }
            if (at >= len) { more = false; break; }
            hold |= (uint32_t)d[at++] << have;
            have += 8;
            block--;
        }
        if (!more) break;
        uint32_t code = hold & ((1u << bits) - 1);
        hold >>= bits;
        have -= bits;
        if (code == wipe) { next = wipe + 2; bits = root + 1; previous = -1; continue; }
        if (code == wipe + 1) break;
        uint32_t depth = 0, walk = code;
        if (code >= next) {
            if (previous < 0 || code > next) break;
            stack[depth++] = head;
            walk = (uint32_t)previous;
        }
        while (walk >= wipe + 2 && depth < 4096) { stack[depth++] = last[walk]; walk = before[walk]; }
        if (walk >= wipe) break;
        head = last[walk];
        stack[depth++] = head;
        if (previous >= 0 && next < 4096) {
            before[next] = (uint16_t)previous;
            last[next++] = head;
            if (next == (1u << bits) && bits < 12) bits++;
        }
        previous = (int)code;
        while (depth > 0 && more) {
            uint8_t color = stack[--depth];
            if (color != clear && color < count) {
                uint8_t *q = out + ((size_t)(y0 + y) * w + x0 + x) * 4;
                memcpy(q, colors + color * 3, 3);
                q[3] = 255;
            }
            if (++x == fw) {
                x = 0;
                if (flags & 0x40) {
                    y += step[pass];
                    while (y >= fh && pass < 3) y = first[++pass];
                } else y++;
                if (y >= fh) more = false;
            }
        }
    }
    return true;
}

static bool read_gif(const uint8_t *d, size_t len, struct picture *p) {
    struct gif g;
    if (!gif_open(d, len, &g)) return false;
    uint8_t *out = calloc((size_t)g.w * g.h, 4);
    if (!out) return false;
    if (!gif_next(d, len, &g, out)) { free(out); return false; }
    p->w = g.w;
    p->h = g.h;
    p->rgba = out;
    return true;
}

/* Averages every source pixel that a target pixel covers, weighted by alpha. */
static bool shrink(struct picture *p, uint32_t w, uint32_t h) {
    uint8_t *out = malloc((size_t)w * h * 4);
    if (!out) return false;
    double sx = (double)p->w / w, sy = (double)p->h / h;
    for (uint32_t y = 0; y < h; y++) {
        double top = y * sy, bottom = (y + 1) * sy;
        for (uint32_t x = 0; x < w; x++) {
            double left = x * sx, right = (x + 1) * sx, sum[4] = { 0 }, area = 0;
            for (uint32_t v = (uint32_t)top; v < p->h && v < bottom; v++) {
                double tall = fmin(bottom, v + 1.0) - fmax(top, v);
                const uint8_t *row = p->rgba + (size_t)v * p->w * 4;
                for (uint32_t u = (uint32_t)left; u < p->w && u < right; u++) {
                    double part = tall * (fmin(right, u + 1.0) - fmax(left, u)), a = part * row[u * 4 + 3];
                    for (int i = 0; i < 3; i++) sum[i] += a * row[u * 4 + (uint32_t)i];
                    sum[3] += a;
                    area += part;
                }
            }
            uint8_t *q = out + ((size_t)y * w + x) * 4;
            for (int i = 0; i < 3; i++) q[i] = sum[3] > 0 ? (uint8_t)(sum[i] / sum[3] + 0.5) : 0;
            q[3] = area > 0 ? (uint8_t)(sum[3] / area + 0.5) : 0;
        }
    }
    free(p->rgba);
    p->rgba = out;
    p->w = w;
    p->h = h;
    return true;
}

static bool sniff(const uint8_t *d, size_t len, uint32_t most, struct picture *p) {
    if (len < 12) return false;
    if (memcmp(d, "\x89PNG", 4) == 0) return read_png(d, len, p);
    if (d[0] == 0xff && d[1] == 0xd8) return read_jpeg(d, len, most, p);
    if (memcmp(d, "RIFF", 4) == 0 && memcmp(d + 8, "WEBP", 4) == 0) return read_webp(d, len, p);
    if (memcmp(d, "GIF8", 4) == 0) return read_gif(d, len, p);
    return false;
}

/* Decodes a picture so that neither side is longer than `most`. Returns NULL when it can't be read. */
void *bloodycord_image_decode(const uint8_t *data, size_t len, uint32_t most, uint32_t *w, uint32_t *h) {
    *w = *h = 0;
    struct picture p = { 0 };
    if (most == 0 || !sniff(data, len, most, &p)) return NULL;
    uint32_t side = p.w > p.h ? p.w : p.h;
    if (side > most) {
        uint32_t tw = (uint32_t)((uint64_t)p.w * most / side), th = (uint32_t)((uint64_t)p.h * most / side);
        if (!shrink(&p, tw ? tw : 1, th ? th : 1)) { free(p.rgba); return NULL; }
    }
    struct picture *kept = malloc(sizeof *kept);
    if (!kept) { free(p.rgba); return NULL; }
    *kept = p;
    *w = p.w;
    *h = p.h;
    return kept;
}

void *bloodycord_image_emoji(const uint8_t *text, size_t len, uint32_t most, uint32_t *w, uint32_t *h) {
    size_t size = 0;
    const unsigned char *file = bloodycord_emoji_file(text, len, &size);
    *w = *h = 0;
    return file ? bloodycord_image_decode(file, size, most, w, h) : NULL;
}

#include "motion.inc"

/* Copies the pixels to `out`, which must hold w * h * 4 bytes, and frees the picture. */
int32_t bloodycord_image_take(void *image, uint8_t *out, size_t cap) {
    struct picture *p = image;
    size_t size = (size_t)p->w * p->h * 4;
    int32_t status = cap >= size ? 0 : -1;
    if (status == 0) memcpy(out, p->rgba, size);
    free(p->rgba);
    free(p);
    return status;
}
