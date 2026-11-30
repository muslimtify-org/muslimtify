#include "theme/theme.h"

Theme theme_make(bool dark) {
  Theme t = {.dark = dark, .c = dark ? PALETTE_DARK : PALETTE_LIGHT, .space = &PALETTE_DARK};
  return t;
}

CC_Color theme_alpha(CC_Color c, float alpha) {
  return (CC_Color){c.r, c.g, c.b, (unsigned char)(alpha * 255.0f)};
}
