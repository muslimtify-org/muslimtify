#include "atoms/atoms.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"

bool ui_chip(const Theme *t, const char *id, const char *label, ChipKind kind) {
  bool filled = kind == CHIP_FILLED;
  CC_Color fill = filled ? t->c.secondary : theme_alpha(t->c.surface, 0);
  Button(
      id,
      .layout = {.padding = PadSymmetric(10, 4), .childAlignment = {.y = AlignYCenter()}},
      .backgroundColor = fill,
      .cornerRadius = RadiusAll(RADIUS_PILL),
      .border = {.color = t->c.border, .width = BorderAll(filled ? 0 : 1)}
  ) {
    Text(
        label,
        .fontId = font_id(FONT_BODY_MEDIUM),
        .fontSize = TYPE_MICRO,
        .textColor = filled ? t->c.on_secondary : t->c.on_surface
    );
  }
  return CC_Clicked(id);
}
