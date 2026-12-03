#include "atoms/atoms.h"
#include "organisms/organisms.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <stdio.h>
#include <time.h>

// Grows with the window up to the design width of 472.
enum { LIST_MIN = 360, LIST_MAX = 472 };

static void prayer_status(
    const MuslimtifyDay *day, const MuslimtifyNext *next, int i, time_t now, char *out, size_t cap
) {
  const MuslimtifyTime *pt = &day->prayers[i].time;
  if (i == day->next && next->prayer == (MuslimtifyPrayerType)i) {
    int h = next->minutes_until / 60, m = next->minutes_until % 60;
    if (h > 0) {
      snprintf(out, cap, "Next, in %d h %d min", h, m);
    } else {
      snprintf(out, cap, "Next, in %d min", m);
    }
  } else if (pt->valid && pt->instant <= now) {
    snprintf(out, cap, "Passed");
  } else {
    snprintf(out, cap, "Later");
  }
}

static void prayer_row(
    const Theme *t, const MuslimtifyDay *day, const MuslimtifyNext *next, int i, int time_format,
    time_t now
) {
  const MuslimtifyPrayer *p = &day->prayers[i];
  bool is_next = i == day->next;
  CC_Color ink = is_next ? t->c.on_secondary : t->c.on_surface;
  char time_str[MUSLIMTIFY_TIME_STR_SIZE];
  char status[48];
  char chip[24];
  muslimtify_format_time(&p->time, time_format, time_str, sizeof time_str);
  prayer_status(day, next, i, now, status, sizeof status);
  char id[32]; // ui_id's ring is too short to hold the row id across its children
  snprintf(id, sizeof id, "prayers.row%d", i);
  Column(
      id,
      .layout =
          {.sizing = {Grow(), Fit()},
           .padding = PadSymmetric(SPACE_4, SPACE_3),
           .childGap = SPACE_2},
      .backgroundColor = theme_glass(is_next ? t->c.secondary : t->c.surface),
      .cornerRadius = RadiusAll(RADIUS_LG),
      .border = {.color = t->c.border, .width = BorderAll(is_next ? 0 : 1)}
  ) {
    Row(ui_id(id, "head", -1),
        .layout = {.sizing = {Grow(), Fit()}, .childAlignment = {.y = AlignYCenter()}}) {
      Column(ui_id(id, "name", -1), .layout = {.sizing = {Grow(), Fit()}, .childGap = 2}) {
        ui_text(
            t,
            muslimtify_prayer_name((MuslimtifyPrayerType)i),
            (TextProps){.role = TEXT_BODY_STRONG, .color = ink}
        );
        ui_text(
            t,
            status,
            (TextProps){.role = TEXT_CAPTION, .color = ink, .alpha = 0.7f, .strong = is_next}
        );
      }
      ui_text(t, time_str, (TextProps){.role = TEXT_HEADING, .color = ink});
    }
    Row(ui_id(id, "chips", -1),
        .layout = {
            .sizing = {Grow(), Fit()}, .childGap = SPACE_1, .childAlignment = {.y = AlignYCenter()}
        }) {
      for (int r = 0; r < p->reminder_count; r++) {
        snprintf(chip, sizeof chip, "%d min", p->reminders[r]);
        ui_chip(t, ui_id(id, "before", r), chip, is_next ? CHIP_OUTLINE : CHIP_FILLED);
      }
      for (int r = 0; r < p->after_reminder_count; r++) {
        snprintf(chip, sizeof chip, "+%d after", p->after_reminders[r]);
        ui_chip(t, ui_id(id, "after", r), chip, CHIP_OUTLINE);
      }
      Row(ui_id(id, "gap", -1), .layout = {.sizing = {Grow(), Fit()}}) {}
      ui_text(
          t,
          p->adhan_enabled ? "Adhan" : "Silent",
          (TextProps){.role = TEXT_MICRO, .color = ink, .alpha = 0.7f, .strong = is_next}
      );
    }
  }
}

PrayerListEvent ui_prayer_list(
    const Theme *t, const MuslimtifyDay *day, const MuslimtifyNext *next, int time_format,
    bool busy, bool adhan_playing
) {
  PrayerListEvent ev = {0};
  time_t now = time(NULL);
  Column(
      "prayers", .layout = {.sizing = {GrowMinMax(LIST_MIN, LIST_MAX), Fit()}, .childGap = SPACE_3}
  ) {
    Row("prayers.head",
        .layout = {.sizing = {Grow(), Fit()}, .childAlignment = {.y = AlignYCenter()}}) {
      Row("prayers.title", .layout = {.sizing = {Grow(), Fit()}}) {
        ui_text(t, "Today's prayers", (TextProps){.role = TEXT_HEADING});
      }
      ev.edit = ui_button(
          t,
          "prayers.edit",
          "Edit in Preferences",
          (ButtonProps){.kind = BUTTON_GHOST, .small = true}
      );
    }
    for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT; i++) {
      prayer_row(t, day, next, i, time_format, now);
    }
    Row("prayers.tests",
        .layout = {.sizing = {Grow(), Fit()}, .padding = {.top = SPACE_2}, .childGap = SPACE_3}) {
      ev.test = ui_button(
          t,
          "prayers.test",
          "Send test notification",
          (ButtonProps){.kind = BUTTON_PRIMARY, .fill_width = true, .disabled = busy}
      );
      if (adhan_playing) {
        ev.stop_adhan = ui_button(
            t,
            "prayers.stop",
            "Stop adhan",
            (ButtonProps){.kind = BUTTON_DANGER, .fill_width = true}
        );
      } else {
        ev.test_adhan = ui_button(
            t,
            "prayers.test_adhan",
            "Test with adhan",
            (ButtonProps){.kind = BUTTON_OUTLINE, .fill_width = true, .disabled = busy}
        );
      }
    }
  }
  return ev;
}
