#include "molecules/molecules.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"

int ui_segmented(
    const Theme *t, const char *id, const char *const *options, int count, int active,
    bool fill_width
) {
  int clicked = -1;
  Row(id,
      .layout =
          {.sizing = {fill_width ? Grow() : Fit(), Fit()}, .padding = PadAll(3), .childGap = 2},
      .backgroundColor = t->c.surface,
      .cornerRadius = RadiusAll(RADIUS_MD),
      .border = {.color = t->c.border, .width = BorderAll(1)}) {
    for (int i = 0; i < count; i++) {
      bool on = i == active;
      const char *oid = ui_id(id, "opt", i);
      Button(
          oid,
          .layout =
              {.sizing = {fill_width ? Grow() : Fit(), Fit()},
               .padding = PadSymmetric(12, 6),
               .childAlignment = {.x = AlignXCenter(), .y = AlignYCenter()}},
          .backgroundColor = on ? t->c.primary : theme_alpha(t->c.surface, 0),
          .cornerRadius = RadiusAll(RADIUS_MD - 3)
      ) {
        Text(
            options[i],
            .fontId = font_id(on ? FONT_BODY_SEMIBOLD : FONT_BODY_MEDIUM),
            .fontSize = theme_font_size(t, TYPE_LABEL),
            .textColor = on ? t->c.on_primary : theme_alpha(t->c.on_surface, 0.8f)
        );
      }
      if (CC_Clicked(oid)) {
        clicked = i;
      }
    }
  }
  return clicked;
}
