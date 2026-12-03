#include "app.h"
#include "actions.h"
#include "parse.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <threads.h>
#include <time.h>

#define TOAST_SECONDS 3.0

static void fill_edits(AppState *s) {
  char buf[32];
  snprintf(buf, sizeof buf, "%.4f", s->location.latitude);
  CC_TextEditSet(&s->lat, s->location.is_set ? buf : "");
  snprintf(buf, sizeof buf, "%.4f", s->location.longitude);
  CC_TextEditSet(&s->lon, s->location.is_set ? buf : "");
  CC_TextEditSet(&s->timezone, s->location.timezone);
  CC_TextEditSet(&s->city, s->location.city);
  CC_TextEditSet(&s->country, s->location.country);
  CC_TextEditSet(&s->adhan_file, s->notification.prayers[MUSLIMTIFY_FAJR].adhan_file);
}

// On Windows the status starts schtasks.exe and waits for it, tens of milliseconds, so only the
// moments that can change what the Service card shows ask for it.
void app_refresh_daemon(AppState *s) {
  if (muslimtify_daemon_status(&s->daemon) != MUSLIMTIFY_OK) {
    memset(&s->daemon, 0, sizeof s->daemon);
  }
}

MuslimtifyError app_open(AppState *s) {
  memset(s, 0, sizeof *s);
  s->adding_prayer = -1;
  s->adding_after = -1;
  s->gps_error = MUSLIMTIFY_OK;
  MuslimtifyError err = muslimtify_open(&s->mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  gui_config_load(&s->cfg);
  s->cfg.mt = s->mt;
  muslimtify_get_location(s->mt, &s->location);
  muslimtify_get_notification(s->mt, &s->notification);
  fill_edits(s);
  app_refresh(s);
  if (muslimtify_location_needs_detect(s->mt)) {
    s->busy = BUSY_DETECT;
  }
  return MUSLIMTIFY_OK;
}

// One busy job at a time. The worker opens its own handle, so it shares no memory with the window
// but this record, which the window reads only after `done` is set.
typedef struct {
  BusyJob kind;
  MuslimtifyError err;
  MuslimtifyDetection det;
  bool fix;
  bool stopped; // the window stopped the test adhan
  atomic_bool done;
} Job;

static Job job;
static thrd_t worker;

static int run_job(void *arg) {
  Job *j = arg;
  Muslimtify *mt = NULL;
  j->err = muslimtify_open(&mt);
  if (j->err == MUSLIMTIFY_OK) {
    switch (j->kind) {
    case BUSY_DETECT:
      j->err = act_detect_location(mt, &j->det);
      break;
    case BUSY_GPS_ON:
      j->err = act_set_gps(mt, true, &j->fix);
      break;
    case BUSY_DAEMON_INSTALL:
      j->err = act_daemon_install();
      break;
    case BUSY_DAEMON_UNINSTALL:
      j->err = act_daemon_uninstall();
      break;
    case BUSY_TEST:
    case BUSY_TEST_ADHAN:
      j->err = act_notify_test(mt, j->kind == BUSY_TEST_ADHAN);
      break;
    case BUSY_NONE:
      break;
    }
    muslimtify_close(mt);
  }
  atomic_store(&j->done, true);
  return 0;
}

void app_close(AppState *s) {
  // A playing test adhan would hold the exit for minutes.
  if (s->busy_running) {
    act_adhan_stop();
    thrd_join(worker, NULL);
    s->busy_running = false;
  }
  muslimtify_close(s->mt);
  s->mt = NULL;
}

// The day `offset` days from today, normalised by mktime.
static struct tm date_from_today(long offset) {
  time_t now = time(NULL);
  struct tm t = *localtime(&now);
  t.tm_hour = 12;
  t.tm_mday += (int)offset;
  t.tm_isdst = -1;
  mktime(&t);
  return t;
}

static MuslimtifyError load_range(AppState *s) {
  struct tm a = date_from_today(s->day_offset);
  struct tm b = a;
  if (s->range_mode == RANGE_WEEK) {
    b.tm_mday += 6;
  } else if (s->range_mode == RANGE_MONTH) {
    if (s->month_year > 0) {
      a.tm_year = s->month_year - 1900;
      a.tm_mon = s->month_month - 1;
      b = a;
    }
    a.tm_mday = 1;
    b.tm_mday = 1;
    b.tm_mon += 1;
    b.tm_mday = 0; // the day before the 1st of next month
  }
  mktime(&a);
  mktime(&b);
  int y1 = a.tm_year + 1900, m1 = a.tm_mon + 1, d1 = a.tm_mday;
  int y2 = b.tm_year + 1900, m2 = b.tm_mon + 1, d2 = b.tm_mday;
  if (s->range_mode == RANGE_CUSTOM) {
    y1 = s->range_start.year, m1 = s->range_start.month, d1 = s->range_start.day;
    y2 = s->range_end.year, m2 = s->range_end.month, d2 = s->range_end.day;
    MuslimtifyError err = muslimtify_check_range(y1, m1, d1, y2, m2, d2, NULL);
    if (err != MUSLIMTIFY_OK) {
      return err;
    }
    // Only the month the table shows is computed: a day costs about 0.1 ms, and a year-long
    // range took tens of milliseconds on every refresh.
    int months = app_custom_months(s);
    s->custom_page = s->custom_page < months ? s->custom_page : months - 1;
    int first = y1 * 12 + (m1 - 1) + s->custom_page;
    if (s->custom_page > 0) {
      y1 = first / 12, m1 = first % 12 + 1, d1 = 1;
    }
    if (s->custom_page < months - 1) {
      struct tm last = {.tm_year = first / 12 - 1900, .tm_mon = first % 12 + 1, .tm_hour = 12};
      last.tm_isdst = -1;
      mktime(&last); // day 0 of the next month: the last of this one
      y2 = last.tm_year + 1900, m2 = last.tm_mon + 1, d2 = last.tm_mday;
    }
  }
  return muslimtify_range(
      s->mt, y1, m1, d1, y2, m2, d2, s->range, MUSLIMTIFY_MAX_RANGE_DAYS, &s->range_count
  );
}

int app_custom_months(const AppState *s) {
  return (s->range_end.year - s->range_start.year) * 12 + s->range_end.month -
         s->range_start.month + 1;
}

void app_set_screen(AppState *s, Screen screen) {
  muslimtify_reload(s->mt);
  s->screen = screen;
  app_refresh(s);
  if (screen == SCREEN_PREFERENCES && s->prefs_section == PREFS_SECTION_SERVICE) {
    app_refresh_daemon(s);
  }
}

void app_refresh(AppState *s) {
  muslimtify_get_location(s->mt, &s->location);
  muslimtify_get_notification(s->mt, &s->notification);
  muslimtify_get_method(s->mt, &s->method);
  s->madhab = muslimtify_get_madhab(s->mt);
  s->time_format = muslimtify_time_format(s->mt);
  if (muslimtify_today(s->mt, s->day_offset, &s->day) != MUSLIMTIFY_OK) {
    memset(&s->day, 0, sizeof s->day);
    s->day.next = -1;
  }
  if (muslimtify_next(s->mt, &s->next) != MUSLIMTIFY_OK) {
    memset(&s->next, 0, sizeof s->next);
    s->next.prayer = MUSLIMTIFY_PRAYER_COUNT;
  }
  s->range_count = 0;
  // The range is the Week tab's alone. app_set_screen refreshes on the way in.
  MuslimtifyError err = s->screen == SCREEN_WEEK ? load_range(s) : MUSLIMTIFY_OK;
  s->range_error = MUSLIMTIFY_OK;
  if (err != MUSLIMTIFY_OK) {
    s->range_count = 0;
    // No location is shown by its own empty state, not as an error.
    if (err != MUSLIMTIFY_ERR_NO_LOCATION) {
      s->range_error = err;
    }
  }
}

void app_toast(AppState *s, MuslimtifyError err, const char *ok_message) {
  const char *msg = err == MUSLIMTIFY_OK ? ok_message : muslimtify_get_error(err);
  if (!msg) {
    return;
  }
  snprintf(s->toast, sizeof s->toast, "%s", msg);
  s->toast_error = err != MUSLIMTIFY_OK;
  s->toast_until = GetTime() + TOAST_SECONDS;
}

void app_stop_adhan(AppState *s) {
  MuslimtifyError err = act_adhan_stop();
  // The test job ends within moments and reports the stop itself.
  if (err == MUSLIMTIFY_OK && app_adhan_playing(s)) {
    job.stopped = true;
    return;
  }
  if (err == MUSLIMTIFY_ERR_ADHAN_NOT_PLAYING) {
    app_toast(s, MUSLIMTIFY_OK, "No adhan is playing");
  } else {
    app_toast(s, err, "Adhan stopped");
  }
}

void app_queue(AppState *s, BusyJob kind) {
  if (s->busy == BUSY_NONE) {
    s->busy = kind;
  }
}

bool app_adhan_playing(const AppState *s) {
  return s->busy_running && s->busy == BUSY_TEST_ADHAN;
}

// The toast text for a finished job, and its error after the GPS errors move to the Location card.
static const char *job_result(AppState *s, MuslimtifyError *err) {
  switch (job.kind) {
  case BUSY_DETECT: {
    const char *warning = *err == MUSLIMTIFY_OK ? muslimtify_detection_warning(&job.det) : NULL;
    return warning                                   ? warning
           : job.det.source == MUSLIMTIFY_SOURCE_GPS ? "Location set from GPS"
                                                     : "Location detected from your IP address";
  }
  case BUSY_GPS_ON:
    // A GPS failure is shown in the Location card's note instead of a toast.
    if (*err >= MUSLIMTIFY_ERR_GPS_NO_DAEMON && *err <= MUSLIMTIFY_ERR_GPS_UNAVAILABLE) {
      s->gps_error = *err;
      *err = MUSLIMTIFY_OK;
      return NULL;
    }
    return job.fix ? "GPS enabled" : "GPS enabled, waiting for a fix";
  case BUSY_DAEMON_INSTALL:
    return "Background service installed";
  case BUSY_DAEMON_UNINSTALL:
    return "Background service removed";
  case BUSY_TEST:
  case BUSY_TEST_ADHAN:
    return job.stopped ? "Adhan stopped" : "Test sent";
  case BUSY_NONE:
    break;
  }
  return NULL;
}

void app_run_busy(AppState *s) {
  if (s->busy == BUSY_NONE) {
    return;
  }
  if (!s->busy_running) {
    job.kind = s->busy;
    job.err = MUSLIMTIFY_OK;
    job.det = (MuslimtifyDetection){0};
    job.fix = false;
    job.stopped = false;
    atomic_store(&job.done, false);
    if (thrd_create(&worker, run_job, &job) != thrd_success) {
      s->busy = BUSY_NONE;
      app_toast(s, MUSLIMTIFY_ERR_NO_MEMORY, NULL);
      return;
    }
    s->busy_running = true;
    return;
  }
  if (!atomic_load(&job.done)) {
    return;
  }
  thrd_join(worker, NULL);
  s->busy_running = false;
  s->busy = BUSY_NONE;
  MuslimtifyError err = job.err;
  const char *ok = job_result(s, &err);
  // The worker saved through its own handle.
  muslimtify_reload(s->mt);
  app_refresh(s);
  if (job.kind == BUSY_DAEMON_INSTALL || job.kind == BUSY_DAEMON_UNINSTALL) {
    app_refresh_daemon(s);
  }
  fill_edits(s);
  app_toast(s, err, ok);
}
