#ifndef MUSLIMTIFY_GUI_THEME_H
#define MUSLIMTIFY_GUI_THEME_H

#include "tokens/palette.h"
#include <stdbool.h>

typedef struct {
  bool dark;
  Palette c;            // the active palette
  const Palette *space; // the palette the sky dial always uses (dark)
} Theme;

Theme theme_make(bool dark);
// c with its alpha replaced by alpha (0..1).
CC_Color theme_alpha(CC_Color c, float alpha);

#endif
