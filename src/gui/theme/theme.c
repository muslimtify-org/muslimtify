#include "theme/theme.h"
#include "tokens/tokens.h"
#include <math.h>

Theme theme_make(bool dark, float text_scale) {
  Theme t = {
      .dark = dark,
      .text_scale = text_scale,
      .c = dark ? PALETTE_DARK : PALETTE_LIGHT,
      .space = &PALETTE_DARK
  };
  return t;
}

CC_Color theme_alpha(CC_Color c, float alpha) {
  return (CC_Color){c.r, c.g, c.b, (unsigned char)(alpha * 255.0f)};
}

uint16_t theme_font_size(const Theme *t, int size) {
  return (uint16_t)lroundf((float)size * t->text_scale);
}

Theme theme_on_sky(const Theme *t) {
  Theme sky = *t;
  sky.c = t->sky_dark ? PALETTE_DARK : PALETTE_LIGHT;
  return sky;
}

CC_Color theme_glass(CC_Color c) {
  return theme_alpha(c, GLASS_ALPHA);
}
