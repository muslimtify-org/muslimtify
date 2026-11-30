#define _POSIX_C_SOURCE 200809L
#include "test_support.h"

#include "astro/astro.h"
#include "muslimtify.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int passed = 0;
static int failed = 0;

static char tmpdir[256];

static void check_bool(const char *test, bool cond) {
  if (cond) {
    passed++;
  } else {
    failed++;
    fprintf(stderr, "FAIL [%s]\n", test);
  }
}

int main(void) {
  if (!test_tmpdir(tmpdir, sizeof(tmpdir), "guiastro")) {
    fprintf(stderr, "FATAL: cannot create a temp directory\n");
    return 1;
  }
  test_set_config_home(tmpdir);

  const double lat = -6.2146;
  const double lon = 106.8451;
  Muslimtify *mt = NULL;
  MuslimtifyDay day;
  check_bool("open", muslimtify_open(&mt) == MUSLIMTIFY_OK);
  if (mt == NULL) {
    return 1;
  }
  check_bool("coordinates", muslimtify_set_coordinates(mt, lat, lon) == MUSLIMTIFY_OK);
  check_bool("timezone", muslimtify_set_timezone(mt, "Asia/Jakarta") == MUSLIMTIFY_OK);
  check_bool("method", muslimtify_set_method(mt, "kemenag") == MUSLIMTIFY_OK);
  check_bool("day", muslimtify_day(mt, 2026, 11, 30, &day) == MUSLIMTIFY_OK);

  double fajr = astro_sun_altitude(lat, lon, day.prayers[MUSLIMTIFY_FAJR].time.instant);
  double isha = astro_sun_altitude(lat, lon, day.prayers[MUSLIMTIFY_ISHA].time.instant);
  double dhuhr = astro_sun_altitude(lat, lon, day.prayers[MUSLIMTIFY_DHUHR].time.instant);
  printf("fajr %.3f isha %.3f dhuhr %.3f\n", fajr, isha, dhuhr);
  check_bool("fajr altitude", fabs(fajr - (-20.0)) < 1.0);
  check_bool("isha altitude", fabs(isha - (-18.0)) < 1.0);
  check_bool("dhuhr altitude", dhuhr > 60.0);

  time_t t = (time_t)1796023500;
  struct tm tm;
  gmtime_r(&t, &tm);
  check_bool("moon instant", tm.tm_year == 126 && tm.tm_mon == 10 && tm.tm_mday == 30 &&
                                 tm.tm_hour == 7 && tm.tm_min == 25);
  double illum = astro_moon_illumination(t);
  printf("illumination %.4f\n", illum);
  check_bool("moon illumination", fabs(illum - 0.695) < 0.05);

  muslimtify_close(mt);
  test_remove_tree(tmpdir);
  printf("gui astro: %d passed, %d failed\n", passed, failed);
  return failed == 0 ? 0 : 1;
}
