#define _POSIX_C_SOURCE 200809L
#include "test_support.h"

#include "app/actions.h"
#include "app/parse.h"
#include "muslimtify.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed = 0;
static Muslimtify *mt = NULL;

static void check(const char *name, bool cond) {
  if (!cond) {
    failed++;
    fprintf(stderr, "FAIL [%s]\n", name);
  }
}

// Drop the handle and read the file again, so a getter shows what was saved.
static void reopen(void) {
  muslimtify_close(mt);
  mt = NULL;
  if (muslimtify_open(&mt) != MUSLIMTIFY_OK) {
    fprintf(stderr, "FATAL: reopen\n");
    exit(1);
  }
}

static MuslimtifyNotification notif(void) {
  MuslimtifyNotification n;
  reopen();
  muslimtify_get_notification(mt, &n);
  return n;
}

static MuslimtifyLocation loc(void) {
  MuslimtifyLocation l;
  reopen();
  muslimtify_get_location(mt, &l);
  return l;
}

static bool is_ok(MuslimtifyError e) {
  return e == MUSLIMTIFY_OK;
}

static void test_prayers(const char *dir) {
  MuslimtifyNotification n;
  check("enabled", is_ok(act_set_enabled(mt, MUSLIMTIFY_FAJR, false)));
  check("enabled saved", !notif().prayers[MUSLIMTIFY_FAJR].enabled);
  check("adhan", is_ok(act_set_adhan(mt, MUSLIMTIFY_FAJR, true)));
  check("adhan saved", notif().prayers[MUSLIMTIFY_FAJR].adhan_enabled);

  // A fresh config starts every prayer with reminders 30, 15, 5.
  check("add 20", is_ok(act_add_reminder(mt, MUSLIMTIFY_FAJR, false, " 20 ")));
  n = notif();
  check("sorted desc", n.prayers[MUSLIMTIFY_FAJR].reminder_count == 4 &&
                           n.prayers[MUSLIMTIFY_FAJR].reminders[0] == 30 &&
                           n.prayers[MUSLIMTIFY_FAJR].reminders[1] == 20 &&
                           n.prayers[MUSLIMTIFY_FAJR].reminders[2] == 15);
  check("duplicate", !is_ok(act_add_reminder(mt, MUSLIMTIFY_FAJR, false, "20")));
  check("remove 0", is_ok(act_remove_reminder(mt, MUSLIMTIFY_FAJR, false, 0)));
  n = notif();
  check("removed", n.prayers[MUSLIMTIFY_FAJR].reminder_count == 3 &&
                       n.prayers[MUSLIMTIFY_FAJR].reminders[0] == 20);

  check("add after", is_ok(act_add_reminder(mt, MUSLIMTIFY_DHUHR, true, "10")));
  check("add after 5", is_ok(act_add_reminder(mt, MUSLIMTIFY_DHUHR, true, "5")));
  n = notif();
  check("after sorted asc", n.prayers[MUSLIMTIFY_DHUHR].after_reminder_count == 2 &&
                                n.prayers[MUSLIMTIFY_DHUHR].after_reminders[0] == 5);
  check("copy", is_ok(act_copy_reminders_to_all(mt, MUSLIMTIFY_DHUHR)));
  n = notif();
  check("isha after copied", n.prayers[MUSLIMTIFY_ISHA].after_reminder_count == 2 &&
                                 n.prayers[MUSLIMTIFY_ISHA].after_reminders[0] == 5 &&
                                 n.prayers[MUSLIMTIFY_ISHA].after_reminders[1] == 10);

  check("offset asr", is_ok(act_step_offset(mt, MUSLIMTIFY_ASR, 2)));
  check("offset asr saved", notif().prayers[MUSLIMTIFY_ASR].offset == 2);
  check("offset all", is_ok(act_step_offset(mt, ACT_ALL_PRAYERS, -1)));
  n = notif();
  check("offset all saved",
        n.prayers[MUSLIMTIFY_ASR].offset == 1 && n.prayers[MUSLIMTIFY_FAJR].offset == -1);

  char file[600];
  snprintf(file, sizeof file, "%s/adhan.mp3", dir);
  FILE *f = fopen(file, "w");
  if (f) {
    fputs("x", f);
    fclose(f);
  }
  check("adhan file", is_ok(act_set_adhan_file(mt, file)));
  n = notif();
  check("adhan file saved", strstr(n.prayers[MUSLIMTIFY_ISHA].adhan_file, "adhan.mp3") != NULL);
  char before[MUSLIMTIFY_PATH_SIZE];
  snprintf(before, sizeof before, "%s", n.prayers[MUSLIMTIFY_FAJR].adhan_file);
  check("adhan missing", !is_ok(act_set_adhan_file(mt, "/nonexistent/none.mp3")));
  check("adhan unchanged", strcmp(notif().prayers[MUSLIMTIFY_FAJR].adhan_file, before) == 0);

  check("sound", is_ok(act_set_sound(mt, MUSLIMTIFY_SOUND_OFF)));
  check("sound saved", notif().sound_mode == MUSLIMTIFY_SOUND_OFF);
  check("urgency", is_ok(act_set_urgency(mt, MUSLIMTIFY_URGENCY_LOW)));
  check("urgency saved", notif().urgency == MUSLIMTIFY_URGENCY_LOW);

  // Errors leave the saved value alone.
  check("abc", !is_ok(act_add_reminder(mt, MUSLIMTIFY_FAJR, false, "abc")));
  check("zero", !is_ok(act_add_reminder(mt, MUSLIMTIFY_FAJR, false, "0")));
  n = notif();
  check("reminders unchanged", n.prayers[MUSLIMTIFY_FAJR].reminder_count == 3);
  check("offset 60", !is_ok(act_step_offset(mt, MUSLIMTIFY_ASR, 60)));
  check("offset unchanged", notif().prayers[MUSLIMTIFY_ASR].offset == 1);
}

static void test_settings(void) {
  check("location",
        is_ok(act_set_manual_location(mt, "-6.2146", "106.8451", "Asia/Jakarta", "Jakarta", "ID")));
  MuslimtifyLocation l = loc();
  check("location saved", l.latitude < -6.2 && l.latitude > -6.3 && l.longitude > 106.8 &&
                              strcmp(l.timezone, "Asia/Jakarta") == 0 &&
                              strcmp(l.city, "Jakarta") == 0 && strcmp(l.country, "ID") == 0);
  check("refresh", is_ok(act_set_refresh_interval(mt, 7200)));
  check("refresh saved", loc().refresh_interval == 7200);

  check("method", is_ok(act_set_method(mt, "mwl")));
  MuslimtifyMethodInfo m;
  reopen();
  muslimtify_get_method(mt, &m);
  check("method saved", strcmp(m.key, "mwl") == 0);
  check("from country", is_ok(act_method_from_country(mt)));
  reopen();
  muslimtify_get_method(mt, &m);
  char got[64];
  snprintf(got, sizeof got, "%s", m.key);
  muslimtify_set_method_from_country(mt);
  muslimtify_get_method(mt, &m);
  check("from country saved", strcmp(got, m.key) == 0 && strcmp(got, "mwl") != 0);

  check("madhab", is_ok(act_set_madhab(mt, MUSLIMTIFY_MADHAB_HANAFI)));
  reopen();
  check("madhab saved", muslimtify_get_madhab(mt) == MUSLIMTIFY_MADHAB_HANAFI);
  check("format", is_ok(act_set_time_format(mt, 12)));
  reopen();
  check("format saved", muslimtify_time_format(mt) == 12);

  // Errors.
  check("lat 91", !is_ok(act_set_manual_location(mt, "91", "106", "", "", "")));
  check("tz", !is_ok(act_set_manual_location(mt, "-6", "106", "Mars/Base", "", "")));
  l = loc();
  check("location unchanged",
        l.latitude < -6.2 && l.latitude > -6.3 && strcmp(l.timezone, "Asia/Jakarta") == 0);
  check("method nope", !is_ok(act_set_method(mt, "nope")));
  reopen();
  muslimtify_get_method(mt, &m);
  check("method unchanged", strcmp(m.key, got) == 0);
  check("refresh 10", !is_ok(act_set_refresh_interval(mt, 10)));
  check("refresh unchanged", loc().refresh_interval == 7200);
  check("format 13", !is_ok(act_set_time_format(mt, 13)));
  reopen();
  check("format unchanged", muslimtify_time_format(mt) == 12);
}

static void test_parse(void) {
  int y, m, d;
  check("date ok", is_ok(parse_date("2026-11-30", &y, &m, &d)) && y == 2026 && m == 11 && d == 30);
  check("date short", !is_ok(parse_date("2026-1130", &y, &m, &d)));
  check("date junk", !is_ok(parse_date("2026-11-30x", &y, &m, &d)));
  double v;
  check("double ok", is_ok(parse_double(" -6.5 ", &v)) && v < -6.4);
  check("double empty", !is_ok(parse_double("", &v)));
  check("double nan", !is_ok(parse_double("nan", &v)));
  check("double junk", !is_ok(parse_double("1x", &v)));
}

static void test_fresh(void) {
  Muslimtify *second = NULL;
  check("second open", is_ok(muslimtify_open(&second)));
  check("second city", is_ok(muslimtify_set_city(second, "Bandung")));
  check("second save", is_ok(muslimtify_save(second)));
  muslimtify_close(second);
  check("gui disable asr", is_ok(act_set_enabled(mt, MUSLIMTIFY_ASR, false)));
  MuslimtifyNotification n = notif();
  check("asr disabled", !n.prayers[MUSLIMTIFY_ASR].enabled);
  check("city kept", strcmp(loc().city, "Bandung") == 0);

  char before[MUSLIMTIFY_PATH_SIZE];
  snprintf(before, sizeof before, "%s", notif().prayers[MUSLIMTIFY_FAJR].adhan_file);
  check("adhan empty", act_set_adhan_file(mt, "") == MUSLIMTIFY_ERR_INVALID_VALUE);
  check("adhan null", act_set_adhan_file(mt, NULL) == MUSLIMTIFY_ERR_INVALID_VALUE);
  check("adhan empty unchanged", strcmp(notif().prayers[MUSLIMTIFY_FAJR].adhan_file, before) == 0);
}

int main(void) {
  char dir[256];
  if (!test_tmpdir(dir, sizeof dir, "guiactions")) {
    fprintf(stderr, "FATAL: cannot create a temp directory\n");
    return 1;
  }
  test_set_config_home(dir);
  test_set_cache_home(dir);
  if (muslimtify_open(&mt) != MUSLIMTIFY_OK) {
    return 1;
  }
  test_prayers(dir);
  test_settings();
  test_fresh();
  test_parse();
  muslimtify_close(mt);
  test_remove_tree(dir);
  if (failed != 0) {
    fprintf(stderr, "%d failed\n", failed);
    return 1;
  }
  printf("all passed\n");
  return 0;
}
