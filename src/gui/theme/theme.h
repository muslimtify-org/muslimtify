#ifndef MUSLIMTIFY_GUI_THEME_H
#define MUSLIMTIFY_GUI_THEME_H

#include "tokens/palette.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
  bool dark;
  float text_scale;     // multiplies every TYPE_* size
  Palette c;            // the active palette
  const Palette *space; // the palette the sky dial always uses (dark)
} Theme;

Theme theme_make(bool dark, float text_scale);
// A TYPE_* size or a text-bound length (chip height, label box) at the theme's text scale.
uint16_t theme_font_size(const Theme *t, int size);
// c with its alpha replaced by alpha (0..1).
CC_Color theme_alpha(CC_Color c, float alpha);

#endif
