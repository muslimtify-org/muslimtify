#ifndef MUSLIMTIFY_GUI_APP_H
#define MUSLIMTIFY_GUI_APP_H

#include "core/gui_config.h"
#include "molecules/molecules.h"
#include "muslimtify.h"
#include <ccompose.h>

typedef enum { SCREEN_TODAY, SCREEN_WEEK, SCREEN_PREFERENCES, SCREEN_COUNT } Screen;
typedef enum { RANGE_WEEK, RANGE_MONTH, RANGE_CUSTOM } RangeMode;
enum { PREFS_SECTION_SERVICE = 4 }; // the Preferences section with the service card
typedef enum {
  BUSY_NONE,
  BUSY_DETECT,
  BUSY_GPS_ON,
  BUSY_DAEMON_INSTALL,
  BUSY_DAEMON_UNINSTALL,
  BUSY_TEST,
  BUSY_TEST_ADHAN
} BusyJob;

typedef struct {
  Muslimtify *mt;
  GuiConfig cfg;
  Screen screen;
  long day_offset; // Today's date stepper
  MuslimtifyDay day;
  MuslimtifyNext next;
  MuslimtifyLocation location;
  MuslimtifyNotification notification;
  MuslimtifyMethodInfo method;
  MuslimtifyMadhab madhab;
  int time_format;
  MuslimtifyDaemonStatus daemon;
  RangeMode range_mode;
  MuslimtifyDay range[MUSLIMTIFY_MAX_RANGE_DAYS];
  size_t range_count;
  MuslimtifyError range_error; // why range is empty, shown as a toast only when the user applies it
  UiDate range_start, range_end; // the custom range
  DatePicker start_picker, end_picker;
  int month_year, month_month; // the month Month mode shows, 0 for the current one
  bool month_open, year_open;  // its dropdowns
  int custom_page;             // the month of a custom range the table shows
  bool custom_open;            // its dropdown
  CC_TextEdit lat, lon, timezone, city, country, adhan_file;
  CC_TextEdit add_minutes[MUSLIMTIFY_PRAYER_COUNT][2]; // [prayer][after]
  int adding_prayer, adding_after;                     // -1 when no add field is open
  bool method_open, refresh_open;                      // dropdowns
  bool location_manual;      // Manual picked while auto-detect is still on
  MuslimtifyError gps_error; // the last failed GPS switch-on, MUSLIMTIFY_OK when none
  float prefs_scroll_y;      // CC_Scroll state lives here too
  int prefs_section;         // the Preferences section the drawer shows
  BusyJob busy;              // queued, or running on the worker thread
  bool busy_running;
  char toast[256];
  bool toast_error;
  double toast_until; // GetTime() deadline
} AppState;

MuslimtifyError app_open(AppState *s);
void app_close(AppState *s);
// Re-read every snapshot from the handle (after any action or a minute tick).
void app_refresh(AppState *s);
// Switch screen after taking up config changes made elsewhere.
void app_set_screen(AppState *s, Screen screen);
// Ask for the background service's status. It waits for systemctl or schtasks, so only the
// Service section of Preferences asks, and only when it opens.
void app_refresh_daemon(AppState *s);
// How many months a custom range touches. The table shows one of them, custom_page.
int app_custom_months(const AppState *s);
void app_toast(AppState *s, MuslimtifyError err, const char *ok_message);
// Stop a playing adhan and toast the outcome.
void app_stop_adhan(AppState *s);
// Queue a busy job unless one is already queued or running.
void app_queue(AppState *s, BusyJob job);
// Called once a frame: starts the queued job on a worker thread, so the window keeps drawing while
// it runs, and takes up its result once it is done.
void app_run_busy(AppState *s);
// True while the test adhan plays, which is when it can be stopped.
bool app_adhan_playing(const AppState *s);

#endif // MUSLIMTIFY_GUI_APP_H
