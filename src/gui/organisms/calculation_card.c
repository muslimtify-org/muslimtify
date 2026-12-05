#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <string.h>

// vibekit: fixed cap on the method list, raise it if the library grows past it.
enum { METHODS_MAX = 64 };

CalculationEvent ui_calculation_card(
    const Theme *t, const MuslimtifyMethodInfo *method, MuslimtifyMadhab madhab, int time_format,
    bool *method_open
) {
  static const char *const madhabs[] = {"Shafi'i", "Hanafi"};
  static const char *const formats[] = {"24-hour", "12-hour"};
  // The method table is static in the library, so the names are read once.
  static const char *names[METHODS_MAX];
  static const char *keys[METHODS_MAX];
  static int count = -1;
  if (count < 0) {
    size_t total = muslimtify_method_count();
    count = 0;
    for (size_t i = 0; i < total && count < METHODS_MAX; i++) {
      MuslimtifyMethodInfo info;
      if (muslimtify_method_at(i, &info) == MUSLIMTIFY_OK) {
        keys[count] = info.key;
        names[count] = info.name[0] != '\0' ? info.name : info.key;
        count++;
      }
    }
  }
  int selected = -1;
  for (int i = 0; i < count; i++) {
    if (method->key != NULL && strcmp(keys[i], method->key) == 0) {
      selected = i;
    }
  }
  CalculationEvent ev = {.method = -1, .madhab = -1};
  Column("calc", UI_CARD(t)) {
    Column("calc.method", .layout = {.sizing = {Grow(), Fit()}, .childGap = 6}) {
      ui_text(t, "Method", (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
      Row("calc.method.row",
          .layout = {
              .sizing = {Grow(), Fit()},
              .childGap = SPACE_2,
              .childAlignment = {.y = AlignYCenter()}
          }) {
        int pick =
            ui_dropdown(t, "calc.method.dd", "Pick a method", names, count, selected, method_open);
        if (pick >= 0) {
          ev.method = pick;
        }
        ev.from_country = ui_button(
            t, "calc.country", "Choose from my country", (ButtonProps){.kind = BUTTON_SOFT}
        );
      }
    }
    Row("calc.options", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_6}) {
      Column("calc.madhab", .layout = {.childGap = SPACE_2}) {
        ui_text(t, "Madhab for Asr", (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
        ev.madhab = ui_segmented(t, "calc.madhab.seg", madhabs, 2, (int)madhab, false);
      }
      Column("calc.clock", .layout = {.childGap = SPACE_2}) {
        ui_text(t, "Clock", (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
        int f = ui_segmented(t, "calc.clock.seg", formats, 2, time_format == 12 ? 1 : 0, false);
        if (f >= 0) {
          ev.format = f == 1 ? 12 : 24;
        }
      }
    }
  }
  return ev;
}
