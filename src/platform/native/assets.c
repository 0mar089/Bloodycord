/* Files built into the program: fonts and emoji pictures.
 * Fonts are handed to the text engine as paths, so each one becomes an anonymous in-memory file. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "assets.h"

#pragma clang diagnostic ignored "-Wc23-extensions"

static const unsigned char regular[] = {
#embed "../../../assets/fonts/DMSans-Regular.ttf"
};
static const unsigned char medium[] = {
#embed "../../../assets/fonts/DMSans-Medium.ttf"
};
static const unsigned char semibold[] = {
#embed "../../../assets/fonts/DMSans-SemiBold.ttf"
};
static const unsigned char bold[] = {
#embed "../../../assets/fonts/DMSans-Bold.ttf"
};
static const unsigned char italic[] = {
#embed "../../../assets/fonts/DMSans-Italic.ttf"
};
static const unsigned char bold_italic[] = {
#embed "../../../assets/fonts/DMSans-BoldItalic.ttf"
};
static const unsigned char icons[] = {
#embed "../../../assets/fonts/BloodycordIcons.ttf"
};
/* The fonts of display name styles, in the order of STYLE_FONTS in src/ui/components/components.blood. */
static const unsigned char style_sakura[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Sakura.ttf"
};
static const unsigned char style_jellybean[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Jellybean.ttf"
};
static const unsigned char style_modern[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Modern.ttf"
};
static const unsigned char style_medieval[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Medieval.otf"
};
static const unsigned char style_8bit[] = {
#embed "../../../assets/fonts/display-names/DisplayName-8Bit.ttf"
};
static const unsigned char style_vampyre[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Vampyre.ttf"
};
static const unsigned char style_tempo[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Tempo.ttf"
};
static const unsigned char style_monkeybars[] = {
#embed "../../../assets/fonts/display-names/DisplayName-MonkeyBars.ttf"
};
static const unsigned char style_mainframe[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Mainframe.ttf"
};
static const unsigned char style_headbang[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Headbang.ttf"
};
static const unsigned char style_journal[] = {
#embed "../../../assets/fonts/display-names/DisplayName-Journal.ttf"
};
static const unsigned char twemoji[] = {
#embed "../../../assets/emoji/twemoji.pack"
};

#ifdef __linux__
#include <stdio.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

int64_t bloodycord_utc_offset(void) {
    time_t now = time(NULL);
    struct tm local;
    return localtime_r(&now, &local) ? (int64_t)local.tm_gmtoff : 0;
}

/* Writes the path of font `which` and returns its length, or 0. The file lives as long as the program. */
uint32_t bloodycord_font_path(uint32_t which, uint8_t *out, size_t cap) {
    static const struct { const unsigned char *data; size_t len; } fonts[] = {
        { regular, sizeof regular }, { medium, sizeof medium }, { semibold, sizeof semibold },
        { bold, sizeof bold }, { italic, sizeof italic }, { icons, sizeof icons },
        { style_sakura, sizeof style_sakura },
        { style_jellybean, sizeof style_jellybean },
        { style_modern, sizeof style_modern },
        { style_medieval, sizeof style_medieval },
        { style_8bit, sizeof style_8bit },
        { style_vampyre, sizeof style_vampyre },
        { style_tempo, sizeof style_tempo },
        { style_monkeybars, sizeof style_monkeybars },
        { style_mainframe, sizeof style_mainframe },
        { style_headbang, sizeof style_headbang },
        { style_journal, sizeof style_journal },
        { bold_italic, sizeof bold_italic },
    };
    enum { COUNT = sizeof fonts / sizeof *fonts };
    static int files[COUNT];
    if (which >= COUNT) return 0;
    if (files[which] == 0) {
        int fd = memfd_create("bloodycord-font", MFD_CLOEXEC);
        if (fd < 0) return 0;
        for (size_t done = 0; done < fonts[which].len;) {
            ssize_t n = write(fd, fonts[which].data + done, fonts[which].len - done);
            if (n <= 0) { close(fd); return 0; }
            done += (size_t)n;
        }
        files[which] = fd;
    }
    int n = snprintf((char *)out, cap, "/proc/self/fd/%d", files[which]);
    return n > 0 && (size_t)n < cap ? (uint32_t)n : 0;
}
#else
#include <time.h>

int64_t bloodycord_utc_offset(void) {
    time_t now = time(NULL);
    struct tm local;
#ifdef _WIN32
    struct tm shown;
    if (localtime_s(&shown, &now)) return 0;
    local = shown;
    time_t as_utc = _mkgmtime(&local);
    return as_utc == (time_t)-1 ? 0 : (int64_t)(as_utc - now);
#else
    return localtime_r(&now, &local) ? (int64_t)local.tm_gmtoff : 0;
#endif
}

uint32_t bloodycord_font_path(uint32_t which, uint8_t *out, size_t cap) {
    (void)which; (void)out; (void)cap; (void)regular; (void)medium; (void)semibold; (void)bold; (void)italic; (void)bold_italic; (void)icons;
    (void)style_sakura; (void)style_jellybean; (void)style_modern; (void)style_medieval; (void)style_8bit; (void)style_vampyre; (void)style_tempo; (void)style_monkeybars; (void)style_mainframe; (void)style_headbang; (void)style_journal;
    return 0;
}
#endif

/* ---- emoji ---- */

#define ENTRY 56u
#define KEY_MAX 47u

static uint32_t u32_at(const unsigned char *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* Keys are sorted by their bytes, and a prefix sorts before what it begins. */
static const unsigned char *find_key(const uint8_t *key, size_t len) {
    uint32_t low = 0, high = u32_at(twemoji);
    while (low < high) {
        uint32_t mid = low + (high - low) / 2;
        const unsigned char *entry = twemoji + 4 + ENTRY * mid;
        size_t size = entry[0];
        int order = memcmp(entry + 1, key, size < len ? size : len);
        if (order == 0) order = size < len ? -1 : size > len ? 1 : 0;
        if (order == 0) return entry;
        if (order < 0) low = mid + 1; else high = mid;
    }
    return NULL;
}

/* The longest emoji at the start of `text`. Returns the bytes it takes, or 0. */
static size_t longest(const uint8_t *text, size_t len, const unsigned char **found) {
    uint8_t key[KEY_MAX];
    size_t ends[16], keys[16], chars = 0, used = 0, at = 0;
    bool first_marked = false;
    if (len == 0 || (text[0] < 0xc2 && text[0] != '#' && text[0] != '*' && (text[0] < '0' || text[0] > '9'))) return 0;
    while (at < len && chars < 16) {
        size_t size = text[at] < 0x80 ? 1 : text[at] < 0xe0 ? 2 : text[at] < 0xf0 ? 3 : 4;
        if (at + size > len || used + size > KEY_MAX) break;
        if (size == 3 && text[at] == 0xef && text[at + 1] == 0xb8 && text[at + 2] == 0x8f) {
            if (chars == 0) break;
            at += 3;
            ends[chars - 1] = at;
            if (chars == 1) first_marked = true;
            continue;
        }
        memcpy(key + used, text + at, size);
        used += size;
        at += size;
        keys[chars] = used;
        ends[chars++] = at;
    }
    for (size_t n = chars; n > 0; n--) {
        const unsigned char *entry = find_key(key, keys[n - 1]);
        if (!entry) continue;
        /* Signs such as (c) and arrows are text unless the writer asked for the picture. */
        bool sign = n == 1 && (keys[0] < 3 || (keys[0] == 3 && key[0] == 0xe2 && key[1] < 0x98));
        if (sign && !first_marked && !(key[0] == 0xe2 && (key[1] == 0x8c || key[1] == 0x8f || key[1] == 0x97))) continue;
        if (found) *found = entry;
        return ends[n - 1];
    }
    return 0;
}

uint32_t bloodycord_emoji_length(const uint8_t *text, size_t len) { return (uint32_t)longest(text, len, NULL); }

const unsigned char *bloodycord_emoji_file(const uint8_t *text, size_t len, size_t *size) {
    const unsigned char *entry = NULL;
    if (longest(text, len, &entry) == 0) return NULL;
    *size = u32_at(entry + 52);
    return twemoji + u32_at(entry + 48);
}
