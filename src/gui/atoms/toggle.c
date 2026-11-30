#include "atoms/atoms.h"
#include "tokens/tokens.h"

bool ui_toggle(const Theme *t, const char *id, bool on) {
  Button(
      id,
      .layout =
          {.sizing = {Fixed(40), Fixed(22)},
           .padding = PadAll(3),
           .childAlignment = {.x = on ? AlignXEnd() : AlignXStart(), .y = AlignYCenter()}},
      .backgroundColor = on ? t->c.primary : t->c.accent,
      .cornerRadius = RadiusAll(RADIUS_PILL),
      .border = {.color = t->c.border, .width = BorderAll(on ? 0 : 1)}
  ) {
    Row(ui_id(id, "knob", -1),
        .layout = {.sizing = {Fixed(16), Fixed(16)}},
        .backgroundColor = on ? t->c.on_primary : theme_alpha(t->c.on_surface, 0.45f),
        .cornerRadius = RadiusAll(RADIUS_PILL)) {}
  }
  return CC_Clicked(id);
}
