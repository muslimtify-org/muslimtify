#include "app/actions.h"
#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "screens/screens.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <raylib.h>
#include <stdio.h>
#include <time.h>

enum {
  DATE_FIELD_W = 140,
  TABLE_DAY_W = 64,
  TABLE_CELL_W = 100,
  GRID_PRAYER_W = 110,
  GRID_DAY_W = 90,
  MONTH_PICK_W = 180,
  YEAR_PICK_W = 120,
  YEAR_SPAN = 5, // the year list runs this many years either side of the current one
  YEAR_COUNT = 2 * YEAR_SPAN + 1,
  RANGE_MONTHS_MAX = 13 // MUSLIMTIFY_MAX_RANGE_DAYS touches at most this many months
};

static const char *const MONTH_NAMES[] = {
    "January",
    "February",
    "March",
    "April",
    "May",
    "June",
    "July",
    "August",
    "September",
    "October",
    "November",
    "December",
};

static CC_Scroll table_scroll;

static bool is_today(const MuslimtifyDay *d, const struct tm *now) {
  return d->year == now->tm_year + 1900 && d->month == now->tm_mon + 1 && d->day == now->tm_mday;
}

// A prayer's time for a table cell, with " *" when it is the next prayer.
static void cell_time(const AppState *s, const MuslimtifyDay *d, int i, char *out, size_t size) {
  char tm[MUSLIMTIFY_TIME_STR_SIZE];
  muslimtify_format_time(&d->prayers[i].time, s->time_format, tm, sizeof tm);
  bool next = s->next.prayer == (MuslimtifyPrayerType)i &&
              s->next.time.instant == d->prayers[i].time.instant;
  snprintf(out, size, next ? "%s *" : "%s", tm);
}

static void seed_custom_range(AppState *s) {
  if (s->range_count == 0) {
    return;
  }
  const MuslimtifyDay *a = &s->range[0];
  const MuslimtifyDay *b = &s->range[s->range_count - 1];
  s->range_start = (UiDate){.year = a->year, .month = a->month, .day = a->day};
  s->range_end = (UiDate){.year = b->year, .month = b->month, .day = b->day};
}

static long date_key(const UiDate *d) {
  return (long)d->year * 10000 + d->month * 100 + d->day;
}

// The two date pickers. A pick shows the new range at once, and a start after the end, or an
// end before the start, moves the other date with it.
static void custom_dates(AppState *s, const Theme *t) {
  bool start_was_open = s->start_picker.open;
  bool end_was_open = s->end_picker.open;
  bool picked = false;
  Row("week.start.w", .layout = {.sizing = {Fixed(DATE_FIELD_W), Fit()}}) {
    if (ui_date_picker(t, "week.start", &s->range_start, &s->start_picker)) {
      picked = true;
      if (date_key(&s->range_start) > date_key(&s->range_end)) {
        s->range_end = s->range_start;
      }
    }
  }
  ui_text(t, "to", (TextProps){.role = TEXT_BODY, .alpha = 0.7f});
  Row("week.end.w", .layout = {.sizing = {Fixed(DATE_FIELD_W), Fit()}}) {
    if (ui_date_picker(t, "week.end", &s->range_end, &s->end_picker)) {
      picked = true;
      if (date_key(&s->range_end) < date_key(&s->range_start)) {
        s->range_start = s->range_end;
      }
    }
  }
  if (s->start_picker.open && !start_was_open) {
    s->end_picker.open = false;
  }
  if (s->end_picker.open && !end_was_open) {
    s->start_picker.open = false;
  }
  if (picked) {
    s->custom_page = 0;
    table_scroll = (CC_Scroll){0};
    app_refresh(s);
    app_toast(s, s->range_error, NULL);
  }
}

// The month Month mode shows: the picked one, or the current one before any pick.
static void shown_month(const AppState *s, const struct tm *now, int *year, int *month) {
  *year = s->month_year > 0 ? s->month_year : now->tm_year + 1900;
  *month = s->month_year > 0 ? s->month_month : now->tm_mon + 1;
}

// "December v  2026 v", beside the range tabs.
static void month_picker(AppState *s, const Theme *t, const struct tm *now) {
  static char year_text[YEAR_COUNT][12];
  static const char *years[YEAR_COUNT];
  int first_year = now->tm_year + 1900 - YEAR_SPAN;
  for (int i = 0; i < YEAR_COUNT; i++) {
    snprintf(year_text[i], sizeof year_text[i], "%d", first_year + i);
    years[i] = year_text[i];
  }
  int year, month;
  shown_month(s, now, &year, &month);
  bool month_was_open = s->month_open;
  bool year_was_open = s->year_open;
  int pick_month = -1, pick_year = -1;
  Row("week.month",
      .layout = {
          .sizing = {Fit(), Fit()}, .childGap = SPACE_3, .childAlignment = {.y = AlignYCenter()}
      }) {
    Row("week.month.m", .layout = {.sizing = {Fixed(MONTH_PICK_W), Fit()}}) {
      pick_month =
          ui_dropdown(t, "week.month.dd", "Month", MONTH_NAMES, 12, month - 1, &s->month_open);
    }
    Row("week.month.y", .layout = {.sizing = {Fixed(YEAR_PICK_W), Fit()}}) {
      pick_year = ui_dropdown(
          t, "week.year.dd", "Year", years, YEAR_COUNT, year - first_year, &s->year_open
      );
    }
  }
  // The dropdowns share one scroll state, so opening one closes the other.
  if (s->month_open && !month_was_open) {
    s->year_open = false;
  }
  if (s->year_open && !year_was_open) {
    s->month_open = false;
  }
  if (pick_month >= 0 || pick_year >= 0) {
    s->month_year = pick_year >= 0 ? first_year + pick_year : year;
    s->month_month = pick_month >= 0 ? pick_month + 1 : month;
    app_refresh(s);
  }
}

static void week_controls(AppState *s, const Theme *t, const struct tm *now) {
  static const char *const ranges[] = {"Week", "Month", "Custom range"};
  static const char *const formats[] = {"24-hour", "12-hour"};
  Row("week.controls",
      .layout = {
          .sizing = {Grow(), Fit()}, .childGap = SPACE_4, .childAlignment = {.y = AlignYCenter()}
      }) {
    int pick = ui_segmented(t, "week.range", ranges, 3, (int)s->range_mode, false);
    if (pick >= 0 && pick != (int)s->range_mode) {
      s->range_mode = (RangeMode)pick;
      if (s->range_mode == RANGE_CUSTOM) {
        s->custom_page = 0;
        seed_custom_range(s);
      } else {
        app_refresh(s);
      }
    }
    if (s->range_mode == RANGE_MONTH) {
      month_picker(s, t, now);
    }
    if (s->range_mode == RANGE_CUSTOM) {
      custom_dates(s, t);
    }
    Row("week.controls.gap", .layout = {.sizing = {Grow(), Fit()}}) {}
    int fmt = ui_segmented(t, "week.format", formats, 2, s->time_format == 12 ? 1 : 0, false);
    if (fmt >= 0) {
      int want = fmt == 1 ? 12 : 24;
      if (want != s->time_format) {
        app_toast(s, act_set_time_format(s->mt, want), NULL);
        app_refresh(s);
      }
    }
  }
}

// Today's column is a tinted stripe, rounded at its top and bottom ends.
static CC_Color day_fill(const Theme *t, bool today) {
  return today ? theme_glass(t->c.secondary) : theme_alpha(t->c.surface, 0);
}

// The renderer rounds a fill's four corners alike, so today's header paints its own: rounded on
// top, square at the bottom where it meets the stripe. Three shapes that never overlap keep a
// see-through fill even.
static void paint_top_rounded(CC_BoundingBox bb, void *user) {
  const CC_Color *c = user;
  Color col = {(unsigned char)c->r, (unsigned char)c->g, (unsigned char)c->b, (unsigned char)c->a};
  float r = RADIUS_SM;
  DrawCircleSector((Vector2){bb.x + r, bb.y + r}, r, 180, 270, 8, col);
  DrawCircleSector((Vector2){bb.x + bb.width - r, bb.y + r}, r, 270, 360, 8, col);
  DrawRectangleRec((Rectangle){bb.x + r, bb.y, bb.width - 2 * r, r}, col);
  DrawRectangleRec((Rectangle){bb.x, bb.y + r, bb.width, bb.height - r}, col);
}

// The week: the days across the top, the prayers down the side.
static void week_grid(const AppState *s, const Theme *t, const struct tm *now) {
  Column("week.grid", .layout = {.sizing = {Grow(), Fit()}}) {
    Row("week.ghead", .layout = {.sizing = {Grow(), Fit()}}) {
      Row("week.gh.p", .layout = {.sizing = {GrowMinMax(GRID_PRAYER_W, 0), Fit()}}) {}
      static CC_Color today_fill;
      today_fill = day_fill(t, true);
      for (size_t c = 0; c < s->range_count; c++) {
        bool today = is_today(&s->range[c], now);
        CC_Color ink = today ? t->c.on_secondary : t->c.on_surface;
        char name[16], date[16];
        ui_week_day_text(&s->range[c], name, sizeof name, date, sizeof date);
        DrawColumn(
            ui_id("week.gh", "d", (int)c),
            today ? paint_top_rounded : NULL,
            &today_fill,
            .layout = {
                .sizing = {GrowMinMax(GRID_DAY_W, 0), Fit()},
                .padding = PadSymmetric(SPACE_3, SPACE_3),
                .childGap = 2
            }
        ) {
          ui_text(t, name, (TextProps){.role = TEXT_BODY_STRONG, .color = ink});
          ui_text(
              t,
              date,
              (TextProps){.role = TEXT_CAPTION, .color = ink, .alpha = 0.7f, .strong = today}
          );
        }
      }
    }
    for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT; i++) {
      bool last = i == MUSLIMTIFY_PRAYER_COUNT - 1;
      const char *rid = CC_StrIntern(ui_id("week.grow", "p", i)).chars;
      Row(rid,
          .layout = {.sizing = {Grow(), Fit()}},
          .border = {.color = t->c.border, .width = BorderOnly(.top = 1)}) {
        Row(ui_id(rid, "name", -1),
            .layout = {
                .sizing = {GrowMinMax(GRID_PRAYER_W, 0), Fit()},
                .padding = PadSymmetric(SPACE_4, SPACE_3)
            }) {
          ui_text(
              t,
              muslimtify_prayer_name((MuslimtifyPrayerType)i),
              (TextProps){.role = TEXT_BODY_STRONG}
          );
        }
        for (size_t c = 0; c < s->range_count; c++) {
          const MuslimtifyDay *d = &s->range[c];
          bool today = is_today(d, now);
          CC_Color ink = today ? t->c.on_secondary : t->c.on_surface;
          char tm[MUSLIMTIFY_TIME_STR_SIZE + 2];
          cell_time(s, d, i, tm, sizeof tm);
          float r = last ? (float)RADIUS_SM : 0.0f;
          Row(ui_id(rid, "c", (int)c),
              .layout =
                  {.sizing = {GrowMinMax(GRID_DAY_W, 0), Fit()},
                   .padding = PadSymmetric(SPACE_3, SPACE_3),
                   .childAlignment = {.y = AlignYCenter()}},
              .backgroundColor = day_fill(t, today),
              .cornerRadius = RadiusOnly(.bottomLeft = r, .bottomRight = r)) {
            ui_text(t, tm, (TextProps){.role = TEXT_BODY, .color = ink, .strong = today});
          }
        }
      }
    }
  }
}

static void table_cell(const Theme *t, const char *id, float width, const char *text, TextProps p) {
  Row(id, .layout = {.sizing = {width > 0 ? GrowMinMax(width, 0) : Grow(), Fit()}}) {
    ui_text(t, text, p);
  }
}

// "November v  <  >": the month of a custom range the table shows, one month at a time.
static void custom_pager(AppState *s, const Theme *t) {
  static char text[RANGE_MONTHS_MAX][24];
  static const char *names[RANGE_MONTHS_MAX];
  int n = app_custom_months(s);
  n = n < RANGE_MONTHS_MAX ? n : RANGE_MONTHS_MAX;
  bool years = s->range_start.year != s->range_end.year;
  for (int i = 0; i < n; i++) {
    int m = s->range_start.year * 12 + (s->range_start.month - 1) + i;
    if (years) {
      snprintf(text[i], sizeof text[i], "%s %d", MONTH_NAMES[m % 12], m / 12);
    } else {
      snprintf(text[i], sizeof text[i], "%s", MONTH_NAMES[m % 12]);
    }
    names[i] = text[i];
  }
  int page = s->custom_page;
  Row("week.pager", .layout = {.childGap = SPACE_2, .childAlignment = {.y = AlignYCenter()}}) {
    Row("week.pager.m", .layout = {.sizing = {Fixed(MONTH_PICK_W), Fit()}}) {
      int pick = ui_dropdown(t, "week.pager.dd", "Month", names, n, page, &s->custom_open);
      if (pick >= 0) {
        page = pick;
      }
    }
    ButtonProps nav = {.kind = BUTTON_OUTLINE, .small = true};
    nav.disabled = page == 0;
    if (ui_button(t, "week.pager.prev", "<", nav)) {
      page--;
    }
    nav.disabled = page == n - 1;
    if (ui_button(t, "week.pager.next", ">", nav)) {
      page++;
    }
  }
  if (page != s->custom_page) {
    s->custom_page = page;
    table_scroll = (CC_Scroll){0};
    app_refresh(s);
  }
}

static void week_table(const AppState *s, const Theme *t, const struct tm *now) {
  CC_ScrollUpdate(&table_scroll, "week.rows", .vertical = true, .wheel = true, .drag = true);
  Column("week.table", .layout = {.sizing = {Grow(), Grow()}, .childGap = SPACE_2}) {
    Row("week.thead", .layout = {.sizing = {Grow(), Fit()}, .padding = PadSymmetric(SPACE_4, 0)}) {
      table_cell(t, "week.th.day", TABLE_DAY_W, "DAY", (TextProps){.role = TEXT_EYEBROW});
      for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT; i++) {
        char name[16];
        snprintf(name, sizeof name, "%s", muslimtify_prayer_name((MuslimtifyPrayerType)i));
        for (char *c = name; *c != '\0'; c++) {
          *c = (char)((*c >= 'a' && *c <= 'z') ? *c - 32 : *c);
        }
        table_cell(
            t, ui_id("week.th", "p", i), TABLE_CELL_W, name, (TextProps){.role = TEXT_EYEBROW}
        );
      }
    }
    Column(
        "week.rows", .clip = ClipY(table_scroll.offset), .layout = {.sizing = {Grow(), Grow()}}
    ) {
      for (size_t r = 0; r < s->range_count; r++) {
        const MuslimtifyDay *d = &s->range[r];
        bool today = is_today(d, now);
        CC_Color ink = today ? t->c.on_secondary : t->c.on_surface;
        char id[32], label[8];
        snprintf(id, sizeof id, "week.row%zu", r);
        snprintf(label, sizeof label, "%02d", d->day);
        Row(id,
            .layout =
                {.sizing = {Grow(), Fit()},
                 .padding = PadSymmetric(SPACE_4, SPACE_2),
                 .childAlignment = {.y = AlignYCenter()}},
            .backgroundColor = today ? theme_glass(t->c.secondary) : theme_alpha(t->c.surface, 0),
            .border = {.color = t->c.border, .width = BorderOnly(.bottom = today ? 0 : 1)}) {
          table_cell(
              t,
              ui_id(id, "day", -1),
              TABLE_DAY_W,
              label,
              (TextProps){.role = TEXT_BODY_STRONG, .color = ink}
          );
          for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT; i++) {
            char tm[MUSLIMTIFY_TIME_STR_SIZE + 2];
            cell_time(s, d, i, tm, sizeof tm);
            table_cell(
                t,
                ui_id(id, "c", i),
                TABLE_CELL_W,
                tm,
                (TextProps){.role = TEXT_BODY, .color = ink, .strong = today}
            );
          }
        }
      }
    }
  }
}

void screen_week(AppState *s, const Theme *t) {
  time_t now_t = time(NULL);
  struct tm now = *localtime(&now_t);
  char title[MUSLIMTIFY_CITY_SIZE + 40];
  const char *place = s->location.city[0] != '\0' ? s->location.city : s->location.timezone;
  int year, month;
  shown_month(s, &now, &year, &month);
  char picked[24];
  snprintf(picked, sizeof picked, "%s %d", MONTH_NAMES[month - 1], year);
  bool this_month = year == now.tm_year + 1900 && month == now.tm_mon + 1;
  const char *span = s->range_mode == RANGE_WEEK    ? "This week"
                     : s->range_mode == RANGE_MONTH ? (this_month ? "This month" : picked)
                                                    : "These days";
  if (place[0] != '\0') {
    snprintf(title, sizeof title, "%s in %s", span, place);
  } else {
    snprintf(title, sizeof title, "%s", span);
  }
  Column(
      "week",
      .layout = {.sizing = {Grow(), Grow()}, .padding = PadAll(SPACE_12), .childGap = SPACE_6}
  ) {
    ui_text(t, title, (TextProps){.role = TEXT_TITLE});
    week_controls(s, t, &now);
    if (s->range_count == 0) {
      Row("week.empty", .layout = {.sizing = {Grow(), Grow()}}) {
        ui_text(
            t,
            s->location.is_set ? "Pick a range of up to a year." : "Set a location in Preferences.",
            (TextProps){.role = TEXT_BODY}
        );
      }
    } else if (s->range_mode == RANGE_WEEK) {
      week_grid(s, t, &now);
    } else {
      if (s->range_mode == RANGE_CUSTOM) {
        custom_pager(s, t);
      }
      week_table(s, t, &now);
    }
    OffsetsEvent ev = ui_offsets_bar(t, &s->notification);
    if (ev.target >= 0) {
      int target = ev.target == OFFSETS_ALL ? ACT_ALL_PRAYERS : ev.target;
      app_toast(s, act_step_offset(s->mt, target, ev.delta), NULL);
      app_refresh(s);
    }
  }
}
