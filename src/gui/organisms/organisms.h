#ifndef MUSLIMTIFY_GUI_ORGANISMS_H
#define MUSLIMTIFY_GUI_ORGANISMS_H

#include "app/app.h"
#include "muslimtify.h"
#include "theme/theme.h"
#include <stdbool.h>

typedef struct {
  int tab; // the clicked Screen, -1 when none
  bool toggle_theme;
} TopbarEvent;
TopbarEvent ui_topbar(const Theme *t, Screen active);
// Releases the icon texture. Call before CC_Shutdown.
void ui_topbar_shutdown(void);

typedef struct {
  bool test;
  bool test_adhan;
  bool stop_adhan;
  bool edit;
} PrayerListEvent;
PrayerListEvent ui_prayer_list(
    const Theme *t, const MuslimtifyDay *day, const MuslimtifyNext *next, int time_format
);

// The weekday name ("Mon"), the date ("12 Jun") and whether the day is a Friday.
bool ui_week_day_text(
    const MuslimtifyDay *day, char *name, size_t name_cap, char *date, size_t date_cap
);

// One day of the week view. prev is the day before it, or NULL, and drives the "+N" shift marks.
void ui_week_column(
    const Theme *t, const char *id, const MuslimtifyDay *day, const MuslimtifyDay *prev, bool today,
    int time_format
);

// The six steppers of the offsets bar: OFFSETS_ALL after the five prayers.
enum { OFFSETS_ALL = MUSLIMTIFY_PRAYER_COUNT };
typedef struct {
  int target; // 0..OFFSETS_ALL, -1 when nothing was clicked
  int delta;  // -1 or +1
} OffsetsEvent;
OffsetsEvent ui_offsets_bar(const Theme *t, const MuslimtifyNotification *n);

#endif
