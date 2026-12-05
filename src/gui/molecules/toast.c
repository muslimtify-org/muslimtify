#include "molecules/molecules.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"

void ui_toast(const Theme *t, const char *message, bool error) {
  Row("ui.toast",
      .layout = {.padding = PadSymmetric(16, 10), .childAlignment = {.y = AlignYCenter()}},
      .backgroundColor = t->c.container_alt,
      .cornerRadius = RadiusAll(RADIUS_MD),
      .border = {.color = error ? t->c.error : t->c.primary, .width = BorderAll(1)},
      .floating = {
          .attachTo = CC_ATTACH_TO_ROOT,
          .attachPoints =
              {.element = CC_ATTACH_POINT_CENTER_BOTTOM, .parent = CC_ATTACH_POINT_CENTER_BOTTOM},
          .offset = {0, -SPACE_6},
          .zIndex = 100
      }) {
    Text(
        message,
        .fontId = font_id(FONT_BODY_MEDIUM),
        .fontSize = theme_font_size(t, TYPE_LABEL),
        .textColor = t->c.on_container_alt
    );
  }
}
