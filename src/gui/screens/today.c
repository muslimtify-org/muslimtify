#include "atoms/atoms.h"
#include "organisms/organisms.h"
#include "organisms/sky_dial.h"
#include "screens/screens.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <raylib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// LIST_MIN and LIST_MAX mirror the prayer list's sizing, HEADER_H the headline block above the
// dial.
enum {
  DIAL_MAX = 470,
  DIAL_MIN = 160,
  LIST_MIN = 360,
  LIST_MAX = 472,
  TOPBAR_H = 72,
  HEADER_H = 150
};

static struct tm local_date(int year, int month, int day) {
  struct tm d = {.tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day, .tm_hour = 12};
  d.tm_isdst = -1;
  mktime(&d);
  return d;
}

static void countdown_text(const AppState *s, char *out, size_t cap) {
  const MuslimtifyNext *n = &s->next;
  if (n->prayer >= MUSLIMTIFY_PRAYER_COUNT) {
    snprintf(out, cap, "No upcoming prayer");
    return;
  }
  time_t now = time(NULL);
  struct tm today = *localtime(&now);
  if (n->time.year != today.tm_year + 1900 || n->time.month != today.tm_mon + 1 ||
      n->time.day != today.tm_mday) {
    snprintf(out, cap, "Next prayer tomorrow");
    return;
  }
  int h = n->minutes_until / 60, m = n->minutes_until % 60;
  if (h > 0) {
    snprintf(out, cap, "%s in %d h %d min", muslimtify_prayer_name(n->prayer), h, m);
  } else {
    snprintf(out, cap, "%s in %d min", muslimtify_prayer_name(n->prayer), m);
  }
}

// The two columns grow evenly until the list reaches LIST_MAX, so the left one gets the rest.
// With the list hidden, the left column has the whole row.
static float dial_size(const Theme *t, bool list_shown, bool *compact) {
  float row = (float)GetScreenWidth() - (list_shown ? 3 : 2) * SPACE_12;
  float list = !list_shown          ? 0
               : row / 2 < LIST_MIN ? LIST_MIN
               : row / 2 > LIST_MAX ? LIST_MAX
                                    : row / 2;
  float h = (float)GetScreenHeight() - TOPBAR_H - 2 * SPACE_12 - HEADER_H;
  float size = sky_dial_fit(t, row - list, h, compact);
  size = size > DIAL_MAX ? DIAL_MAX : size;
  return size < DIAL_MIN ? DIAL_MIN : size;
}

// Clicking a prayer label brings the prayer list back when it is hidden.
static void today_dial(AppState *s, const Theme *t) {
  const MuslimtifyDay *day = &s->day;
  bool kemenag = s->method.key != NULL && strcmp(s->method.key, "kemenag") == 0;
  const char *rules[MUSLIMTIFY_PRAYER_COUNT] = {
      kemenag ? "Sun 20° below" : "Twilight angle",
      "Sun crosses meridian",
      s->madhab == MUSLIMTIFY_MADHAB_HANAFI ? "Shadow = 2× + noon" : "Shadow = 1× + noon",
      "Sunset",
      kemenag ? "Sun 18° below" : "Twilight angle",
  };
  char time_buf[MUSLIMTIFY_PRAYER_COUNT][MUSLIMTIFY_TIME_STR_SIZE];
  const char *times[MUSLIMTIFY_PRAYER_COUNT];
  const char *names[MUSLIMTIFY_PRAYER_COUNT];
  SkyDialInput in = {
      .lat = s->location.latitude,
      .lon = s->location.longitude,
      .utc_offset_hours = s->location.utc_offset,
      .now = time(NULL),
      .next = day->next,
  };
  for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT; i++) {
    const MuslimtifyTime *pt = &day->prayers[i].time;
    in.prayer_minutes[i] = pt->valid ? pt->hour * 60 + pt->minute : -1;
    muslimtify_format_time(pt, s->time_format, time_buf[i], sizeof time_buf[i]);
    times[i] = time_buf[i];
    names[i] = muslimtify_prayer_name((MuslimtifyPrayerType)i);
  }
  float size = dial_size(t, s->cfg.show_prayer_list, &in.compact);
  int picked = ui_sky_dial(t, "today.dial", size, &in, names, times, rules);
  if (picked >= 0 && !s->cfg.show_prayer_list) {
    s->cfg.show_prayer_list = true;
    if (gui_config_save(&s->cfg) != 0) {
      app_toast(s, MUSLIMTIFY_ERR_CONFIG_SAVE, NULL);
    }
  }
}

// Returns the day offset change: -1, +1, or 0. Sets *reset when Today is clicked.
static int date_stepper(const AppState *s, const Theme *t, bool *reset) {
  int delta = 0;
  char label[32];
  struct tm d = local_date(s->day.year, s->day.month, s->day.day);
  strftime(label, sizeof label, "%a %d %b", &d);
  Row("today.date", .layout = {.childGap = SPACE_2, .childAlignment = {.y = AlignYCenter()}}) {
    if (s->day_offset != 0 &&
        ui_button(
            t, "today.date.reset", "Today", (ButtonProps){.kind = BUTTON_GHOST, .small = true}
        )) {
      *reset = true;
    }
    if (ui_button(
            t, "today.date.prev", "<", (ButtonProps){.kind = BUTTON_OUTLINE, .small = true}
        )) {
      delta = -1;
    }
    Row("today.date.label",
        .layout = {.sizing = {Fixed(92), Fit()}, .childAlignment = {.x = AlignXCenter()}}) {
      ui_text(t, label, (TextProps){.role = TEXT_BODY_STRONG});
    }
    if (ui_button(
            t, "today.date.next", ">", (ButtonProps){.kind = BUTTON_OUTLINE, .small = true}
        )) {
      delta = 1;
    }
  }
  return delta;
}

static void today_header(AppState *s, const Theme *t) {
  char countdown[64];
  char line[160];
  countdown_text(s, countdown, sizeof countdown);
  const char *method = s->method.name != NULL && s->method.name[0] != '\0' ? s->method.name
                       : s->method.key != NULL                             ? s->method.key
                                                                           : "";
  if (s->next.prayer < MUSLIMTIFY_PRAYER_COUNT) {
    char at[MUSLIMTIFY_TIME_STR_SIZE];
    muslimtify_format_time(&s->next.time, s->time_format, at, sizeof at);
    snprintf(line, sizeof line, "at %s · %s", at, method);
  } else {
    snprintf(line, sizeof line, "%s", method);
  }
  bool reset = false;
  int delta = 0;
  Column("today.header", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_2}) {
    Row("today.eyebrow",
        .layout = {.sizing = {Grow(), Fit()}, .childAlignment = {.y = AlignYCenter()}}) {
      Row("today.eyebrow.text", .layout = {.sizing = {Grow(), Fit()}}) {
        ui_text(t, "NEXT PRAYER", (TextProps){.role = TEXT_EYEBROW});
      }
      delta = date_stepper(s, t, &reset);
      // Collapse or expand the prayer list beside the dial.
      bool shown = s->cfg.show_prayer_list;
      if (ui_button(
              t,
              "today.list.toggle",
              shown ? "\u00bb" : "\u00ab",
              (ButtonProps){.kind = BUTTON_OUTLINE, .small = true}
          )) {
        s->cfg.show_prayer_list = !shown;
        if (gui_config_save(&s->cfg) != 0) {
          app_toast(s, MUSLIMTIFY_ERR_CONFIG_SAVE, NULL);
        }
      }
    }
    ui_text(t, countdown, (TextProps){.role = TEXT_DISPLAY});
    ui_text(t, line, (TextProps){.role = TEXT_BODY, .alpha = 0.7f});
  }
  if (reset || delta != 0) {
    s->day_offset = reset ? 0 : s->day_offset + delta;
    app_refresh(s);
  }
}

void screen_today(AppState *s, const Theme *t) {
  Row("today",
      .layout = {.sizing = {Grow(), Grow()}, .padding = PadAll(SPACE_12), .childGap = SPACE_12}) {
    Column("today.left", .layout = {.sizing = {Grow(), Grow()}, .childGap = SPACE_6}) {
      today_header(s, t);
      Column(
          "today.dialbox",
          .layout = {.sizing = {Grow(), Grow()}, .childAlignment = {.x = AlignXCenter()}}
      ) {
        if (s->location.is_set) {
          today_dial(s, t);
        } else {
          ui_text(
              t, "Set a location in Preferences to see the sky.", (TextProps){.role = TEXT_BODY}
          );
        }
      }
    }
    if (s->cfg.show_prayer_list) {
      PrayerListEvent ev = ui_prayer_list(
          t, &s->day, &s->next, s->time_format, s->busy != BUSY_NONE, app_adhan_playing(s)
      );
      if (ev.test) {
        app_queue(s, BUSY_TEST);
      } else if (ev.test_adhan) {
        app_queue(s, BUSY_TEST_ADHAN);
      }
      if (ev.edit) {
        app_set_screen(s, SCREEN_PREFERENCES);
      }
      if (ev.stop_adhan) {
        app_stop_adhan(s);
      }
    }
  }
}
