#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <raylib.h>
#include <stdio.h>

// The OFFSET column holds a stepper: two outline buttons and its 56 wide value. CHIP_EST_W
// stands in for a chip's width on the first frame, before it has been measured.
enum {
  COL_PRAYER_W = 88,
  COL_ON_W = 44,
  COL_ADHAN_W = 52,
  COL_OFFSET_W = 156,
  ADD_FIELD_W = 64,
  CHIP_EST_W = 48
};

static float measured_width(const char *id, float fallback) {
  Clay_ElementData d = Clay_GetElementData(CC_SID(CC_StrIntern(id)));
  return d.found ? d.boundingBox.width : fallback;
}

static void head_cell(const Theme *t, const char *id, float width, const char *label) {
  Row(id, .layout = {.sizing = {width > 0 ? Fixed(width) : Grow(), Fit()}}) {
    ui_text(t, label, (TextProps){.role = TEXT_EYEBROW});
  }
}

// One BEFORE or AFTER cell: a chip per reminder, then the add field or its "+" chip. The items
// wrap into lines of at most share wide, measured from the last frame, so both cells stay within
// their even split of the row and grow to the same width. The cell clips horizontally so its
// content never widens the table.
static void reminder_cell(
    const Theme *t, const char *row, int p, bool after, const MuslimtifyPrayerSettings *ps,
    CC_TextEdit *edit, bool adding, float share, NotifEvent *ev
) {
  const int *list = after ? ps->after_reminders : ps->reminders;
  int count = after ? ps->after_reminder_count : ps->reminder_count;
  char cell[48];
  snprintf(cell, sizeof cell, "%s.%s", row, after ? "after" : "before");
  float w[MUSLIMTIFY_MAX_REMINDERS + 1];
  for (int k = 0; k < count; k++) {
    w[k] = measured_width(ui_id(cell, "chip", k), CHIP_EST_W);
  }
  w[count] = adding ? ADD_FIELD_W : measured_width(ui_id(cell, "plus", -1), CHIP_EST_W);
  Column(
      cell, .clip = {.horizontal = true}, .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_1}
  ) {
    int first = 0;
    while (first <= count) {
      int end = first + 1;
      float x = w[first];
      while (end <= count && (share <= 0 || x + SPACE_1 + w[end] <= share)) {
        x += SPACE_1 + w[end];
        end++;
      }
      char line[64];
      snprintf(line, sizeof line, "%s.line%d", cell, first);
      Row(line, .layout = {.childGap = SPACE_1, .childAlignment = {.y = AlignYCenter()}}) {
        for (int r = first; r < end && r < count; r++) {
          char label[16];
          snprintf(label, sizeof label, "%d min", list[r]);
          if (ui_chip(t, ui_id(cell, "chip", r), label, CHIP_FILLED)) {
            *ev = (NotifEvent){.action = NOTIF_REMOVE, .prayer = p, .after = after, .index = r};
          }
        }
        bool last = end > count;
        if (last && adding) {
          int in = 0;
          Row(ui_id(cell, "addbox", -1), .layout = {.sizing = {Fixed(ADD_FIELD_W), Fit()}}) {
            in = ui_text_field(t, ui_id(cell, "add", -1), edit, "min", true);
          }
          if ((in & CC_TEXT_INPUT_SUBMITTED) != 0) {
            *ev = (NotifEvent){.action = NOTIF_SUBMIT_ADD, .prayer = p, .after = after};
          } else if ((in & CC_TEXT_INPUT_BLURRED) != 0 || IsKeyPressed(KEY_ESCAPE)) {
            *ev = (NotifEvent){.action = NOTIF_CLOSE_ADD};
          }
        } else if (last && ui_chip(t, ui_id(cell, "plus", -1), "+", CHIP_OUTLINE)) {
          *ev = (NotifEvent){.action = NOTIF_OPEN_ADD, .prayer = p, .after = after};
          CC_TextInputFocus(ui_id(cell, "add", -1));
        }
      }
      first = end;
    }
  }
}

static void prayer_row(
    const Theme *t, const MuslimtifyDay *day, const MuslimtifyNotification *n, int time_format,
    CC_TextEdit (*add)[2], int adding_prayer, int adding_after, int p, float share, NotifEvent *ev
) {
  const MuslimtifyPrayerSettings *ps = &n->prayers[p];
  char row[32]; // ui_id's ring is too short to hold the row id across its children
  snprintf(row, sizeof row, "notif.row%d", p);
  char time_str[MUSLIMTIFY_TIME_STR_SIZE];
  muslimtify_format_time(&day->prayers[p].time, time_format, time_str, sizeof time_str);
  char offset[16] = "0";
  if (ps->offset != 0) {
    snprintf(offset, sizeof offset, "%+d", ps->offset);
  }
  Row(row,
      .layout = {
          .sizing = {Grow(), Fit()},
          .padding = PadSymmetric(0, SPACE_2),
          .childGap = SPACE_2,
          .childAlignment = {.y = AlignYCenter()}
      }) {
    Column(ui_id(row, "name", -1), .layout = {.sizing = {Fixed(COL_PRAYER_W), Fit()}}) {
      ui_text(
          t, muslimtify_prayer_name((MuslimtifyPrayerType)p), (TextProps){.role = TEXT_BODY_STRONG}
      );
      ui_text(t, time_str, (TextProps){.role = TEXT_CAPTION, .alpha = 0.65f});
    }
    Row(ui_id(row, "on", -1), .layout = {.sizing = {Fixed(COL_ON_W), Fit()}}) {
      if (ui_toggle(t, ui_id(row, "toggle", -1), ps->enabled)) {
        *ev = (NotifEvent){.action = NOTIF_ENABLED, .prayer = p};
      }
    }
    for (int after = 0; after < 2; after++) {
      reminder_cell(
          t,
          row,
          p,
          after,
          ps,
          &add[p][after],
          adding_prayer == p && adding_after == after,
          share,
          ev
      );
    }
    Row(ui_id(row, "adhan", -1), .layout = {.sizing = {Fixed(COL_ADHAN_W), Fit()}}) {
      if (ui_toggle(t, ui_id(row, "adhantoggle", -1), ps->adhan_enabled)) {
        *ev = (NotifEvent){.action = NOTIF_ADHAN, .prayer = p};
      }
    }
    Row(ui_id(row, "offset", -1), .layout = {.sizing = {Fixed(COL_OFFSET_W), Fit()}}) {
      int d = ui_stepper(t, ui_id(row, "step", -1), offset);
      if (d != 0) {
        *ev = (NotifEvent){.action = NOTIF_OFFSET, .prayer = p, .delta = d};
      }
    }
  }
}

NotifEvent ui_notifications_table(
    const Theme *t, const MuslimtifyDay *day, const MuslimtifyNotification *n, int time_format,
    CC_TextEdit (*add)[2], int adding_prayer, int adding_after
) {
  NotifEvent ev = {.action = NOTIF_NONE};
  float fixed = COL_PRAYER_W + COL_ON_W + COL_ADHAN_W + COL_OFFSET_W + 5 * SPACE_2;
  float head = measured_width("notif.head", 0);
  float share = head > fixed ? (head - fixed) / 2 : 0;
  Column("notif", UI_CARD(t)) {
    Row("notif.head", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_2}) {
      head_cell(t, "notif.h.prayer", COL_PRAYER_W, "PRAYER");
      head_cell(t, "notif.h.on", COL_ON_W, "ON");
      head_cell(t, "notif.h.before", 0, "BEFORE ADHAN");
      head_cell(t, "notif.h.after", 0, "AFTER ADHAN");
      head_cell(t, "notif.h.adhan", COL_ADHAN_W, "ADHAN");
      head_cell(t, "notif.h.offset", COL_OFFSET_W, "OFFSET");
    }
    for (int p = 0; p < MUSLIMTIFY_PRAYER_COUNT; p++) {
      ui_divider(t);
      prayer_row(t, day, n, time_format, add, adding_prayer, adding_after, p, share, &ev);
    }
    ui_divider(t);
    if (ui_button(
            t,
            "notif.copy",
            "Copy Fajr's settings to every prayer",
            (ButtonProps){.kind = BUTTON_SOFT, .small = true}
        )) {
      ev.action = NOTIF_COPY_FAJR;
    }
  }
  return ev;
}
