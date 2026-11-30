#include "molecules/molecules.h"
#include "tokens/tokens.h"

int ui_stepper(const Theme *t, const char *id, const char *value) {
  int delta = 0;
  Row(id, .layout = {.childGap = SPACE_2, .childAlignment = {.y = AlignYCenter()}}) {
    if (ui_button(t, ui_id(id, "minus", -1), "-", (ButtonProps){.kind = BUTTON_OUTLINE})) {
      delta = -1;
    }
    Row(ui_id(id, "value", -1),
        .layout = {.sizing = {Fixed(56), Fit()}, .childAlignment = {.x = AlignXCenter()}}) {
      ui_text(t, value, (TextProps){.role = TEXT_BODY_STRONG});
    }
    if (ui_button(t, ui_id(id, "plus", -1), "+", (ButtonProps){.kind = BUTTON_OUTLINE})) {
      delta = 1;
    }
  }
  return delta;
}
