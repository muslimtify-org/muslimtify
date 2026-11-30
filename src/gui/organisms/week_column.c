#include "atoms/atoms.h"
#include "organisms/organisms.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <stdio.h>
#include <time.h>

bool ui_week_day_text(
    const MuslimtifyDay *day, char *name, size_t name_cap, char *date, size_t date_cap
) {
  struct tm d = {.tm_year = day->year - 1900, .tm_mon = day->month - 1, .tm_mday = day->day};
  d.tm_hour = 12;
  d.tm_isdst = -1;
  mktime(&d);
  strftime(name, name_cap, "%a", &d);
  strftime(date, date_cap, "%d %b", &d);
  return d.tm_wday == 5;
}

static int minutes_of(const MuslimtifyTime *t) {
  return t->hour * 60 + t->minute + t->day_offset * 1440;
}

void ui_week_column(
    const Theme *t, const char *id, const MuslimtifyDay *day, const MuslimtifyDay *prev, bool today,
    int time_format
) {
  char name[16], date[16];
  bool friday = ui_week_day_text(day, name, sizeof name, date, sizeof date);
  CC_Color ink = today ? t->c.on_secondary : t->c.on_surface;
  Column(
      id,
      .layout =
          {.sizing = {CLAY_SIZING_GROW(96, 0), Fit()},
           .padding = PadSymmetric(SPACE_3, SPACE_4),
           .childGap = SPACE_2},
      .backgroundColor = theme_glass(today ? t->c.secondary : t->c.surface),
      .cornerRadius = RadiusAll(RADIUS_LG),
      .border = {.color = t->c.border, .width = BorderAll(today ? 0 : 1)}
  ) {
    ui_text(t, name, (TextProps){.role = TEXT_HEADING, .color = ink});
    ui_text(t, date, (TextProps){.role = TEXT_CAPTION, .color = ink, .alpha = 0.7f});
    Row(ui_id(id, "jumuah", -1), .layout = {.sizing = {Grow(), Fixed(theme_font_size(t, 26))}}) {
      if (friday) {
        ui_chip(t, ui_id(id, "chip", -1), "Jumu'ah", today ? CHIP_OUTLINE : CHIP_FILLED);
      }
    }
    for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT; i++) {
      const MuslimtifyTime *pt = &day->prayers[i].time;
      char time_str[MUSLIMTIFY_TIME_STR_SIZE];
      char shift[16] = "";
      muslimtify_format_time(pt, time_format, time_str, sizeof time_str);
      if (prev != NULL && pt->valid && prev->prayers[i].time.valid) {
        int d = minutes_of(pt) - minutes_of(&prev->prayers[i].time);
        if (d != 0) {
          snprintf(shift, sizeof shift, "%+d", d);
        }
      }
      const char *rid = ui_id(id, "row", i);
      Column(rid, .layout = {.sizing = {Grow(), Fit()}, .childGap = 2}) {
        ui_divider(t);
        Row(ui_id(rid, "head", -1),
            .layout = {.sizing = {Grow(), Fit()}, .childAlignment = {.y = AlignYCenter()}}) {
          Row(ui_id(rid, "name", -1), .layout = {.sizing = {Grow(), Fit()}}) {
            ui_text(
                t,
                muslimtify_prayer_name((MuslimtifyPrayerType)i),
                (TextProps){.role = TEXT_CAPTION, .color = ink, .alpha = 0.7f}
            );
          }
          ui_text(t, shift, (TextProps){.role = TEXT_MICRO, .color = ink, .alpha = 0.55f});
        }
        ui_text(t, time_str, (TextProps){.role = TEXT_BODY_STRONG, .color = ink});
      }
    }
  }
}
