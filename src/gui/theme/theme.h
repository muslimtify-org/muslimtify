#ifndef MUSLIMTIFY_GUI_THEME_H
#define MUSLIMTIFY_GUI_THEME_H

#include "tokens/palette.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
  bool dark;
  float text_scale;     // multiplies every TYPE_* size
  bool sky_dark;        // the sky backdrop is dark right now (night, or the dark theme)
  Palette c;            // the active palette
  const Palette *space; // the palette the sky dial always uses (dark)
} Theme;

Theme theme_make(bool dark, float text_scale);
// A TYPE_* size or a text-bound length (chip height, label box) at the theme's text scale.
uint16_t theme_font_size(const Theme *t, int size);
// c with its alpha replaced by alpha (0..1).
CC_Color theme_alpha(CC_Color c, float alpha);
// The theme for text and controls drawn straight on the sky backdrop: the dark palette while the
// sky is dark and the light one by day, whichever theme is chosen.
Theme theme_on_sky(const Theme *t);
// A panel fill that lets the sky show through.
CC_Color theme_glass(CC_Color c);

#endif
