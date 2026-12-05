#include "atoms/atoms.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"

bool ui_button(const Theme *t, const char *id, const char *label, ButtonProps p) {
  const Palette *c = &t->c;
  CC_Color fill = {0}, text = c->on_surface, border = {0};
  switch (p.kind) {
  case BUTTON_PRIMARY:
    fill = c->primary;
    text = c->on_primary;
    break;
  case BUTTON_SOFT:
    fill = c->secondary;
    text = c->on_secondary;
    break;
  case BUTTON_OUTLINE:
    border = c->border;
    break;
  case BUTTON_GHOST:
    if (CC_Hovered(id)) {
      fill = theme_alpha(c->secondary, 0.5f);
    }
    break;
  case BUTTON_DANGER:
    border = c->error;
    text = c->error;
    break;
  }
  // Disabled follows Material: a neutral fill of the text colour at 12% and the label at 38%,
  // whatever the kind. Fading the kind's own colours left white on faded bronze unreadable.
  if (p.disabled) {
    CC_Color ink = t->c.on_surface;
    fill = fill.a ? theme_alpha(ink, 0.12f) : fill;
    text = theme_alpha(ink, 0.38f);
    border = border.a ? theme_alpha(ink, 0.12f) : border;
  }
  uint16_t px = p.small ? 10 : 16;
  uint16_t py = p.small ? 6 : 10;
  Button(
      id,
      .layout =
          {.sizing = {p.fill_width ? Grow() : Fit(), Fit()},
           .padding = PadSymmetric(px, py),
           .childAlignment = {.x = AlignXCenter(), .y = AlignYCenter()}},
      .backgroundColor = fill,
      .cornerRadius = RadiusAll(RADIUS_MD),
      .border = {.color = border, .width = BorderAll(border.a ? 1 : 0)}
  ) {
    Text(
        label,
        .fontId = font_id(FONT_BODY_SEMIBOLD),
        .fontSize = theme_font_size(t, p.small ? TYPE_LABEL : TYPE_BODY),
        .textColor = text
    );
  }
  return !p.disabled && CC_Clicked(id);
}
