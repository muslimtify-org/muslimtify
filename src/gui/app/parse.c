#include "parse.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const char *skip_spaces(const char *p) {
  while (isspace((unsigned char)*p)) {
    p++;
  }
  return p;
}

MuslimtifyError parse_minutes(const char *text, int *out) {
  if (!text || !out) {
    return MUSLIMTIFY_ERR_INVALID_REMINDER;
  }
  char *end = NULL;
  errno = 0;
  long v = strtol(text, &end, 10);
  if (end == text || errno != 0 || *skip_spaces(end) != '\0' || v < 1 || v > 1440) {
    return MUSLIMTIFY_ERR_INVALID_REMINDER;
  }
  *out = (int)v;
  return MUSLIMTIFY_OK;
}

MuslimtifyError parse_double(const char *text, double *out) {
  if (!text || !out) {
    return MUSLIMTIFY_ERR_INVALID_VALUE;
  }
  char *end = NULL;
  errno = 0;
  double v = strtod(text, &end);
  if (end == text || errno != 0 || *skip_spaces(end) != '\0' || !isfinite(v)) {
    return MUSLIMTIFY_ERR_INVALID_VALUE;
  }
  *out = v;
  return MUSLIMTIFY_OK;
}

MuslimtifyError parse_date(const char *text, int *y, int *m, int *d) {
  char extra;
  if (!text || sscanf(text, "%4d-%2d-%2d%c", y, m, d, &extra) != 3) {
    return MUSLIMTIFY_ERR_INVALID_DATE;
  }
  return MUSLIMTIFY_OK;
}
