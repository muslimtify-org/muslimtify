#include "molecules/molecules.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"

int ui_field(
    const Theme *t, const char *id, const char *label, CC_TextEdit *e, const char *suffix,
    const char *hint
) {
  int ev = 0;
  Column(ui_id(id, "col", -1), .layout = {.sizing = {Grow(), Fit()}, .childGap = 6}) {
    ui_text(t, label, (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
    if (suffix) {
      // The suffix is a second layer over the field, right aligned and inert to the pointer.
      Box(ui_id(id, "box", -1),
          .layout = {
              .sizing = {Grow(), Fit()},
              .padding = PadSymmetric(12, 0),
              .childAlignment = {.x = AlignXEnd(), .y = AlignYCenter()}
          }) {
        ev = ui_text_field(t, id, e, NULL, true);
        Text(
            suffix,
            .fontId = font_id(FONT_BODY),
            .fontSize = theme_font_size(t, TYPE_LABEL),
            .textColor = theme_alpha(t->c.on_surface, 0.55f)
        );
      }
    } else {
      ev = ui_text_field(t, id, e, NULL, true);
    }
    if (hint) {
      ui_text(t, hint, (TextProps){.role = TEXT_CAPTION, .alpha = 0.55f});
    }
  }
  return ev;
}
