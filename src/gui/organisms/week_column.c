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
