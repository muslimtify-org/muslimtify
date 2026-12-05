#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <raylib.h>
#include <stdio.h>

// Six steppers fit on one row from this window width up, otherwise they take two rows of three.
enum { ONE_ROW_MIN_WIDTH = 1100, PER_ROW_NARROW = 3 };

static void offset_text(int v, char *out, size_t cap) {
  if (v == 0) {
    snprintf(out, cap, "0");
  } else {
    snprintf(out, cap, "%+d", v);
  }
}

// The All stepper shows the shared offset, or "mixed" when the prayers differ.
static void all_text(const MuslimtifyNotification *n, char *out, size_t cap) {
  for (int i = 1; i < MUSLIMTIFY_PRAYER_COUNT; i++) {
    if (n->prayers[i].offset != n->prayers[0].offset) {
      snprintf(out, cap, "mixed");
      return;
    }
  }
  offset_text(n->prayers[0].offset, out, cap);
}

OffsetsEvent ui_offsets_bar(const Theme *t, const MuslimtifyNotification *n) {
  OffsetsEvent ev = {.target = -1};
  int per_row = GetScreenWidth() >= ONE_ROW_MIN_WIDTH ? OFFSETS_ALL + 1 : PER_ROW_NARROW;
  Column(
      "offsets",
      .layout = {.sizing = {Grow(), Fit()}, .padding = PadAll(SPACE_6), .childGap = SPACE_4},
      .backgroundColor = theme_glass(t->c.surface),
      .cornerRadius = RadiusAll(RADIUS_XL),
      .border = {.color = t->c.border, .width = BorderAll(1)}
  ) {
    Column("offsets.head", .layout = {.sizing = {Grow(), Fit()}, .childGap = 2}) {
      ui_text(t, "Fine-tune times", (TextProps){.role = TEXT_HEADING});
      ui_text(
          t,
          "Move a prayer up to 60 minutes earlier or later to match your mosque.",
          (TextProps){.role = TEXT_CAPTION, .alpha = 0.7f}
      );
    }
    for (int first = 0; first <= OFFSETS_ALL; first += per_row) {
      Row(ui_id("offsets.line", "", first),
          .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_6}) {
        for (int i = first; i < first + per_row && i <= OFFSETS_ALL; i++) {
          char value[16];
          if (i == OFFSETS_ALL) {
            all_text(n, value, sizeof value);
          } else {
            offset_text(n->prayers[i].offset, value, sizeof value);
          }
          char id[32];
          snprintf(id, sizeof id, "offsets.item%d", i);
          Column(id, .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_1}) {
            ui_text(
                t,
                i == OFFSETS_ALL ? "All" : muslimtify_prayer_name((MuslimtifyPrayerType)i),
                (TextProps){.role = TEXT_LABEL, .alpha = 0.7f}
            );
            int d = ui_stepper(t, ui_id(id, "step", -1), value);
            if (d != 0) {
              ev.target = i;
              ev.delta = d;
            }
          }
        }
      }
    }
  }
  return ev;
}
