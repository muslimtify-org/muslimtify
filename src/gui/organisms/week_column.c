#include "organisms/organisms.h"
#include <stdio.h>
#include <time.h>

void ui_week_day_text(
    const MuslimtifyDay *day, char *name, size_t name_cap, char *date, size_t date_cap
) {
  struct tm d = {.tm_year = day->year - 1900, .tm_mon = day->month - 1, .tm_mday = day->day};
  d.tm_hour = 12;
  d.tm_isdst = -1;
  mktime(&d);
  strftime(name, name_cap, "%a", &d);
  strftime(date, date_cap, "%d %b", &d);
}

static int minutes_of(const MuslimtifyTime *t) {
  return t->hour * 60 + t->minute + t->day_offset * 1440;
}

void ui_week_shift(
    const MuslimtifyDay *day, const MuslimtifyDay *prev, int prayer, char *out, size_t cap
) {
  out[0] = '\0';
  const MuslimtifyTime *pt = &day->prayers[prayer].time;
  if (prev == NULL || !pt->valid || !prev->prayers[prayer].time.valid) {
    return;
  }
  int d = minutes_of(pt) - minutes_of(&prev->prayers[prayer].time);
  if (d != 0) {
    snprintf(out, cap, "%+d", d);
  }
}
