#include "atoms/atoms.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"

static bool focus_seen;

bool ui_text_field_take_focus(void) {
  bool seen = focus_seen;
  focus_seen = false;
  return seen;
}

int ui_text_field(
    const Theme *t, const char *id, CC_TextEdit *e, const char *placeholder, bool fill_width
) {
  int ev = TextInput(
      id,
      e,
      .sizing = {fill_width ? Grow() : Fixed(220), Fixed(40)},
      .background = t->c.surface,
      .border = t->c.border,
      .borderFocused = t->c.primary,
      .textColor = t->c.on_surface,
      .placeholderColor = theme_alpha(t->c.on_surface, 0.45f),
      .caretColor = t->c.on_surface,
      .selectionColor = t->c.secondary,
      .cornerRadius = RADIUS_SM,
      .fontId = font_id(FONT_BODY),
      .fontSize = theme_font_size(t, TYPE_BODY),
      .placeholder = placeholder
  );
  focus_seen = focus_seen || CC_TextInputFocused(id);
  return ev;
}
