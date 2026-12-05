#include "atoms/atoms.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"

// ccompose's border renderer does not clamp corner radii, so a RADIUS_PILL outline draws arcs
// across the window. A fixed height gives the pill an exact radius instead.
enum { CHIP_H = 26 };

bool ui_chip(const Theme *t, const char *id, const char *label, ChipKind kind) {
  bool filled = kind == CHIP_FILLED;
  CC_Color fill = filled ? t->c.secondary : theme_alpha(t->c.surface, 0);
  uint16_t h = theme_font_size(t, CHIP_H);
  // At least as wide as it is tall, so a one-glyph chip such as "+" is a circle, not an oval.
  Button(
      id,
      .layout =
          {.sizing = {FitMinMax(h, 0), Fixed(h)},
           .padding = PadSymmetric(10, 0),
           .childAlignment = {.x = AlignXCenter(), .y = AlignYCenter()}},
      .backgroundColor = fill,
      .cornerRadius = RadiusAll(h / 2.0f),
      .border = {.color = t->c.border, .width = BorderAll(filled ? 0 : 1)}
  ) {
    Text(
        label,
        .fontId = font_id(FONT_BODY_MEDIUM),
        .fontSize = theme_font_size(t, TYPE_MICRO),
        .textColor = filled ? t->c.on_secondary : t->c.on_surface
    );
  }
  return CC_Clicked(id);
}
