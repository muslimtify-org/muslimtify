#include "atoms/atoms.h"
#include "theme/fonts.h"
#include <stdio.h>

const char *ui_id(const char *id, const char *suffix, int index) {
  static char ring[4][128];
  static size_t next;
  char *buf = ring[next++ % 4];
  if (index >= 0) {
    snprintf(buf, sizeof ring[0], "%s.%s%d", id, suffix, index);
  } else {
    snprintf(buf, sizeof ring[0], "%s.%s", id, suffix);
  }
  return buf;
}

void ui_text(const Theme *t, const char *s, TextProps p) {
  static const struct {
    FontRole font;
    int size;
    float alpha;
  } spec[] = {
      [TEXT_DISPLAY] = {FONT_DISPLAY, TYPE_DISPLAY, 1},
      [TEXT_TITLE] = {FONT_DISPLAY, TYPE_TITLE, 1},
      [TEXT_HEADING] = {FONT_DISPLAY, TYPE_HEADING, 1},
      [TEXT_BODY] = {FONT_BODY, TYPE_BODY, 1},
      [TEXT_BODY_STRONG] = {FONT_BODY_SEMIBOLD, TYPE_BODY, 1},
      [TEXT_LABEL] = {FONT_BODY_MEDIUM, TYPE_LABEL, 1},
      [TEXT_CAPTION] = {FONT_BODY, TYPE_CAPTION, 1},
      [TEXT_MICRO] = {FONT_BODY_MEDIUM, TYPE_MICRO, 1},
      [TEXT_EYEBROW] = {FONT_BODY_SEMIBOLD, TYPE_CAPTION, 0.55f},
  };
  CC_Color c = p.color;
  if (c.r == 0 && c.g == 0 && c.b == 0 && c.a == 0) {
    c = t->c.on_surface;
  }
  float a = (p.alpha > 0 ? p.alpha : 1.0f) * spec[p.role].alpha;
  if (a < 1.0f) {
    c = theme_alpha(c, a);
  }
  FontRole font = spec[p.role].font;
  if (p.strong && font != FONT_DISPLAY) {
    font = FONT_BODY_SEMIBOLD;
  }
  Text(
      s, .fontId = font_id(font), .fontSize = theme_font_size(t, spec[p.role].size), .textColor = c
  );
}
