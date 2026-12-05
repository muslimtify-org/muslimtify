#ifndef MUSLIMTIFY_GUI_ASTRO_H
#define MUSLIMTIFY_GUI_ASTRO_H
#include <time.h>

// Julian day of a UTC instant.
double astro_julian_day(time_t utc);
// Geometric altitude of the Sun's centre in degrees, for latitude and
// longitude in degrees (east positive) at a UTC instant.
double astro_sun_altitude(double lat, double lon, time_t utc);
#endif
