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

#endif
