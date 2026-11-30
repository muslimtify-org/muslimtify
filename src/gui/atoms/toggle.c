#include "atoms/atoms.h"
#include "tokens/tokens.h"

// Radii are half the fixed heights: ccompose's border renderer does not clamp RADIUS_PILL.
enum { TOGGLE_W = 40, TOGGLE_H = 22, KNOB = 16 };

bool ui_toggle(const Theme *t, const char *id, bool on) {
  Button(
      id,
      .layout =
          {.sizing = {Fixed(TOGGLE_W), Fixed(TOGGLE_H)},
           .padding = PadAll(3),
           .childAlignment = {.x = on ? AlignXEnd() : AlignXStart(), .y = AlignYCenter()}},
      .backgroundColor = on ? t->c.primary : t->c.accent,
      .cornerRadius = RadiusAll(TOGGLE_H / 2),
      .border = {.color = t->c.border, .width = BorderAll(on ? 0 : 1)}
  ) {
    Row(ui_id(id, "knob", -1),
        .layout = {.sizing = {Fixed(KNOB), Fixed(KNOB)}},
        .backgroundColor = on ? t->c.on_primary : theme_alpha(t->c.on_surface, 0.45f),
        .cornerRadius = RadiusAll(KNOB / 2)) {}
  }
  return CC_Clicked(id);
}
