#ifndef MUSLIMTIFY_GUI_FONTS_H
#define MUSLIMTIFY_GUI_FONTS_H

#include "tokens/tokens.h"
#include <stddef.h>
#include <stdint.h>

void fonts_load(void);
uint16_t font_id(FontRole role);
// Finds leaf (such as "fonts/vollkorn/vollkorn.ttf") under the installed share/muslimtify
// directories or the source tree's assets/. Returns 0 and fills dst, or -1.
int fonts_asset_path(char *dst, size_t dst_size, const char *leaf);

#endif
