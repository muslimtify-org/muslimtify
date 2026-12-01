#ifndef MUSLIMTIFY_GUI_ORGANISMS_H
#define MUSLIMTIFY_GUI_ORGANISMS_H

#include "muslimtify.h"
#include "theme/theme.h"
#include <stdbool.h>

typedef struct {
  int tab; // the clicked tab index (a Screen), -1 when none
  bool toggle_theme;
} TopbarEvent;
TopbarEvent ui_topbar(const Theme *t, int active);
// Releases the icon texture. Call before CC_Shutdown.
void ui_topbar_shutdown(void);

typedef struct {
  bool test;
  bool test_adhan;
  bool stop_adhan;
  bool edit;
} PrayerListEvent;
// While busy, a job runs and the test buttons are disabled. While adhan_playing, "Stop adhan" takes
// the place of "Test with adhan".
PrayerListEvent ui_prayer_list(
    const Theme *t, const MuslimtifyDay *day, const MuslimtifyNext *next, int time_format,
    bool busy, bool adhan_playing
);

// The weekday name ("Mon") and the date ("12 Jun").
void ui_week_day_text(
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

// The decoration every Preferences card shares, spread into a Column's options.
#define UI_CARD(t)                                                                        \
  .layout = {.sizing = {Grow(), Fit()}, .padding = PadAll(SPACE_6), .childGap = SPACE_4}, \
  .backgroundColor = theme_glass((t)->c.surface), .cornerRadius = RadiusAll(RADIUS_XL),   \
  .border = {.color = (t)->c.border, .width = BorderAll(1)}

typedef enum {
  NOTIF_NONE,
  NOTIF_ENABLED,
  NOTIF_ADHAN,
  NOTIF_REMOVE,     // prayer, after, index
  NOTIF_OPEN_ADD,   // prayer, after
  NOTIF_SUBMIT_ADD, // prayer, after
  NOTIF_CLOSE_ADD,
  NOTIF_OFFSET, // prayer, delta
  NOTIF_COPY_FAJR
} NotifAction;
typedef struct {
  NotifAction action;
  int prayer;
  bool after;
  int index;
  int delta;
} NotifEvent;
// add[p][after] backs the inline add field, which is open for (adding_prayer, adding_after) only.
NotifEvent ui_notifications_table(
    const Theme *t, const MuslimtifyDay *day, const MuslimtifyNotification *n, int time_format,
    CC_TextEdit (*add)[2], int adding_prayer, int adding_after
);

typedef struct {
  int sound;   // MuslimtifySoundMode, -1 when unchanged
  int urgency; // MuslimtifyUrgency, -1 when unchanged
  bool apply_file;
  bool test;
  bool test_adhan;
  bool stop_adhan;
} SoundEvent;
// While busy, a job runs and the test buttons are disabled. While adhan_playing, "Stop adhan" takes
// the place of "Test with adhan".
SoundEvent ui_sound_card(
    const Theme *t, const MuslimtifyNotification *n, CC_TextEdit *adhan_file, bool busy,
    bool adhan_playing
);

typedef enum { LOCATION_AUTOMATIC, LOCATION_GPS, LOCATION_MANUAL } LocationMode;
typedef struct {
  int mode;          // LocationMode, -1 when not clicked
  long long refresh; // picked interval in seconds, -1 when not picked
  bool save;
  bool detect;
} LocationEvent;
typedef struct {
  const MuslimtifyLocation *location;
  LocationMode mode;
  CC_TextEdit *city, *country, *timezone, *lat, *lon;
  MuslimtifyError gps_error; // the last failed GPS switch-on, MUSLIMTIFY_OK when none
  bool *refresh_open;
  bool busy; // a job runs: "Detect now" is disabled
} LocationProps;
// Edits the text fields and refresh_open in props, never the library.
LocationEvent ui_location_card(const Theme *t, const LocationProps *p);

typedef struct {
  int method; // index for muslimtify_method_at, -1 when not picked
  int madhab; // MuslimtifyMadhab, -1 when unchanged
  int format; // 12 or 24, 0 when unchanged
  bool from_country;
} CalculationEvent;
CalculationEvent ui_calculation_card(
    const Theme *t, const MuslimtifyMethodInfo *method, MuslimtifyMadhab madhab, int time_format,
    bool *method_open
);

typedef struct {
  bool install;
  bool uninstall;
} ServiceEvent;
// While busy, a job runs and both buttons are disabled.
ServiceEvent ui_service_card(const Theme *t, const MuslimtifyDaemonStatus *status, bool busy);

#endif
