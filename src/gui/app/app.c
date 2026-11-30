#include "app.h"
#include "actions.h"
#include "parse.h"
#include <stdio.h>
#include <string.h>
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

void app_close(AppState *s) {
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
    MuslimtifyError err = parse_date(s->range_start.text, &y1, &m1, &d1);
    if (err == MUSLIMTIFY_OK) {
      err = parse_date(s->range_end.text, &y2, &m2, &d2);
    }
    if (err != MUSLIMTIFY_OK) {
      return err;
    }
  }
  return muslimtify_range(
      s->mt, y1, m1, d1, y2, m2, d2, s->range, MUSLIMTIFY_MAX_RANGE_DAYS, &s->range_count
  );
}

void app_set_screen(AppState *s, Screen screen) {
  muslimtify_reload(s->mt);
  s->screen = screen;
  app_refresh(s);
}

void app_refresh(AppState *s) {
  muslimtify_get_location(s->mt, &s->location);
  muslimtify_get_notification(s->mt, &s->notification);
  muslimtify_get_method(s->mt, &s->method);
  s->madhab = muslimtify_get_madhab(s->mt);
  s->time_format = muslimtify_time_format(s->mt);
  if (muslimtify_daemon_status(&s->daemon) != MUSLIMTIFY_OK) {
    memset(&s->daemon, 0, sizeof s->daemon);
  }
  if (muslimtify_today(s->mt, s->day_offset, &s->day) != MUSLIMTIFY_OK) {
    memset(&s->day, 0, sizeof s->day);
    s->day.next = -1;
  }
  if (muslimtify_next(s->mt, &s->next) != MUSLIMTIFY_OK) {
    memset(&s->next, 0, sizeof s->next);
    s->next.prayer = MUSLIMTIFY_PRAYER_COUNT;
  }
  s->range_count = 0;
  MuslimtifyError err = load_range(s);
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
  if (err == MUSLIMTIFY_ERR_ADHAN_NOT_PLAYING) {
    app_toast(s, MUSLIMTIFY_OK, "No adhan is playing");
  } else {
    app_toast(s, err, "Adhan stopped");
  }
}

void app_queue(AppState *s, BusyJob job) {
  if (s->busy == BUSY_NONE) {
    s->busy = job;
  }
}

void app_run_busy(AppState *s) {
  if (s->busy == BUSY_NONE) {
    return;
  }
  if (s->busy_frames < 1) {
    s->busy_frames++;
    return;
  }
  MuslimtifyError err = MUSLIMTIFY_OK;
  const char *ok = NULL;
  switch (s->busy) {
  case BUSY_DETECT: {
    MuslimtifyDetection det = {0};
    err = act_detect_location(s->mt, &det);
    const char *warning = err == MUSLIMTIFY_OK ? muslimtify_detection_warning(&det) : NULL;
    ok = warning                               ? warning
         : det.source == MUSLIMTIFY_SOURCE_GPS ? "Location set from GPS"
                                               : "Location detected from your IP address";
    break;
  }
  case BUSY_GPS_ON: {
    bool fix = false;
    err = act_set_gps(s->mt, true, &fix);
    ok = fix ? "GPS enabled" : "GPS enabled, waiting for a fix";
    // A GPS failure is shown in the Location card's note instead of a toast.
    if (err >= MUSLIMTIFY_ERR_GPS_NO_DAEMON && err <= MUSLIMTIFY_ERR_GPS_UNAVAILABLE) {
      s->gps_error = err;
      err = MUSLIMTIFY_OK;
      ok = NULL;
    }
    break;
  }
  case BUSY_DAEMON_INSTALL:
    err = act_daemon_install();
    ok = "Background service installed";
    break;
  case BUSY_DAEMON_UNINSTALL:
    err = act_daemon_uninstall();
    ok = "Background service removed";
    break;
  case BUSY_TEST:
  case BUSY_TEST_ADHAN:
    err = act_notify_test(s->mt, s->busy == BUSY_TEST_ADHAN);
    ok = "Test sent";
    break;
  case BUSY_NONE:
    break;
  }
  s->busy = BUSY_NONE;
  s->busy_frames = 0;
  app_refresh(s);
  fill_edits(s);
  app_toast(s, err, ok);
}
