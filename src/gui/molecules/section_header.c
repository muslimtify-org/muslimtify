#include "molecules/molecules.h"

void ui_section_header(const Theme *t, const char *title, const char *subtitle) {
  Column(ui_id(title, "header", -1), .layout = {.sizing = {Grow(), Fit()}, .childGap = 2}) {
    ui_text(t, title, (TextProps){.role = TEXT_HEADING});
    if (subtitle && *subtitle) {
      ui_text(t, subtitle, (TextProps){.role = TEXT_CAPTION, .alpha = 0.6f});
    }
  }
}
