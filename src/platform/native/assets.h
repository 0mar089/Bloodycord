#ifndef BLOODYCORD_ASSETS_H
#define BLOODYCORD_ASSETS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The PNG file of the emoji that `text` begins with, or NULL. */
const unsigned char *bloodycord_emoji_file(const uint8_t *text, size_t len, size_t *size);

#endif
