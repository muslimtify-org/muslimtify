#ifndef MUSLIMTIFY_GUI_PARSE_H
#define MUSLIMTIFY_GUI_PARSE_H

#include "muslimtify.h"

// Whole minutes, 1..1440, surrounding spaces allowed.
MuslimtifyError parse_minutes(const char *text, int *out);

// A finite number with nothing but spaces after it.
MuslimtifyError parse_double(const char *text, double *out);

// Exactly yyyy-mm-dd. Whether the date exists is left to muslimtify_check_range.
MuslimtifyError parse_date(const char *text, int *y, int *m, int *d);

#endif // MUSLIMTIFY_GUI_PARSE_H
