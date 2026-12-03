#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "tokens/tokens.h"
#include <stdio.h>
#include <time.h>

enum { CAL_CELL = 36, CAL_PAD = 8, CAL_W = 7 * CAL_CELL + 2 * CAL_PAD, CAL_ROWS = 6 };

static const char *const MONTHS[] = {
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
static const char *const WEEKDAYS[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};

static int days_in_month(int y, int m) {
  static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  return m == 2 && leap ? 29 : days[m - 1];
}

// The column of the month's first day, Monday first.
static int first_column(int y, int m) {
  struct tm d = {.tm_year = y - 1900, .tm_mon = m - 1, .tm_mday = 1, .tm_hour = 12};
  d.tm_isdst = -1;
  mktime(&d);
  return (d.tm_wday + 6) % 7;
}

static void step_month(DatePicker *p, int delta) {
  int m = p->year * 12 + (p->month - 1) + delta;
  p->year = m / 12;
  p->month = m % 12 + 1;
}

bool ui_date_picker(const Theme *t, const char *id, UiDate *value, DatePicker *p) {
  const char *panel_id = CC_StrIntern(ui_id(id, "cal", -1)).chars;
  if (CC_Clicked(id)) {
    p->open = !p->open;
    p->year = value->year;
    p->month = value->month;
  } else if (p->open && CC__MousePressedThisFrame() && !CC_Hovered(panel_id)) {
    p->open = false;
  }

  char label[24];
  snprintf(label, sizeof label, "%02d %.3s %d", value->day, MONTHS[value->month - 1], value->year);
  Button(
      id,
      .layout =
          {.sizing = {Grow(), Fixed(40)},
           .padding = PadSymmetric(12, 0),
           .childAlignment = {.y = AlignYCenter()}},
      .backgroundColor = t->c.surface,
      .cornerRadius = RadiusAll(RADIUS_SM),
      .border = {.color = p->open ? t->c.primary : t->c.border, .width = BorderAll(1)}
  ) {
    ui_text(t, label, (TextProps){.role = TEXT_BODY});
  }
  if (!p->open) {
    return false;
  }

  bool picked = false;
  time_t now_t = time(NULL);
  struct tm now = *localtime(&now_t);
  Column(
      panel_id,
      .layout = {.sizing = {Fixed(CAL_W), Fit()}, .padding = PadAll(CAL_PAD), .childGap = SPACE_1},
      .backgroundColor = t->c.container,
      .cornerRadius = RadiusAll(RADIUS_SM),
      .border = {.color = t->c.border, .width = BorderAll(1)},
      .floating = {
          .attachTo = CC_ATTACH_TO_ELEMENT_WITH_ID,
          .parentId = CC_SID(CC_StrIntern(id)).id,
          .attachPoints =
              {.element = CC_ATTACH_POINT_LEFT_TOP, .parent = CC_ATTACH_POINT_LEFT_BOTTOM},
          .offset = {0, 4},
          .zIndex = 50
      }
  ) {
    char title[24];
    snprintf(title, sizeof title, "%s %d", MONTHS[p->month - 1], p->year);
    Row(ui_id(id, "head", -1),
        .layout = {.sizing = {Grow(), Fit()}, .childAlignment = {.y = AlignYCenter()}}) {
      if (ui_button(
              t, ui_id(id, "prev", -1), "<", (ButtonProps){.kind = BUTTON_GHOST, .small = true}
          )) {
        step_month(p, -1);
      }
      Row(ui_id(id, "title", -1),
          .layout = {.sizing = {Grow(), Fit()}, .childAlignment = {.x = AlignXCenter()}}) {
        ui_text(t, title, (TextProps){.role = TEXT_BODY_STRONG, .color = t->c.on_container});
      }
      if (ui_button(
              t, ui_id(id, "next", -1), ">", (ButtonProps){.kind = BUTTON_GHOST, .small = true}
          )) {
        step_month(p, 1);
      }
    }
    Row(ui_id(id, "weekdays", -1), .layout = {.sizing = {Grow(), Fit()}}) {
      for (int c = 0; c < 7; c++) {
        Row(ui_id(id, "wd", c),
            .layout = {
                .sizing = {Fixed(CAL_CELL), Fixed(CAL_CELL)},
                .childAlignment = {.x = AlignXCenter(), .y = AlignYCenter()}
            }) {
          ui_text(
              t,
              WEEKDAYS[c],
              (TextProps){.role = TEXT_CAPTION, .color = t->c.on_container, .alpha = 0.6f}
          );
        }
      }
    }
    int first = first_column(p->year, p->month);
    int days = days_in_month(p->year, p->month);
    for (int r = 0; r < CAL_ROWS && r * 7 - first < days; r++) {
      Row(ui_id(id, "week", r), .layout = {.sizing = {Grow(), Fit()}}) {
        for (int c = 0; c < 7; c++) {
          int day = r * 7 + c - first + 1;
          const char *cid = CC_StrIntern(ui_id(id, "day", r * 7 + c)).chars;
          if (day < 1 || day > days) {
            Row(cid, .layout = {.sizing = {Fixed(CAL_CELL), Fixed(CAL_CELL)}}) {}
            continue;
          }
          bool selected = day == value->day && p->month == value->month && p->year == value->year;
          bool today =
              day == now.tm_mday && p->month == now.tm_mon + 1 && p->year == now.tm_year + 1900;
          CC_Color fill = selected          ? t->c.primary
                          : CC_Hovered(cid) ? theme_alpha(t->c.on_container, 0.08f)
                                            : theme_alpha(t->c.container, 0);
          CC_Color ink = selected ? t->c.on_primary : t->c.on_container;
          char num[12];
          snprintf(num, sizeof num, "%d", day);
          Button(
              cid,
              .layout =
                  {.sizing = {Fixed(CAL_CELL), Fixed(CAL_CELL)},
                   .childAlignment = {.x = AlignXCenter(), .y = AlignYCenter()}},
              .backgroundColor = fill,
              .cornerRadius = RadiusAll(RADIUS_SM),
              .border = {.color = t->c.primary, .width = BorderAll(today && !selected ? 1 : 0)}
          ) {
            ui_text(t, num, (TextProps){.role = TEXT_BODY, .color = ink});
          }
          if (CC_Clicked(cid)) {
            *value = (UiDate){.year = p->year, .month = p->month, .day = day};
            p->open = false;
            picked = true;
          }
        }
      }
    }
  }
  return picked;
}
