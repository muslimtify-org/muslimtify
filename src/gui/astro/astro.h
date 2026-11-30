#ifndef MUSLIMTIFY_GUI_ASTRO_H
#define MUSLIMTIFY_GUI_ASTRO_H
#include <time.h>

// Julian day of a UTC instant.
double astro_julian_day(time_t utc);
// Geometric altitude of the Sun's centre in degrees, for latitude and
// longitude in degrees (east positive) at a UTC instant.
double astro_sun_altitude(double lat, double lon, time_t utc);
// Moon age in days since new moon (0 .. 29.53).
double astro_moon_age(time_t utc);
// Fraction of the Moon's disc that is lit (0 .. 1).
double astro_moon_illumination(time_t utc);
// Moon's elongation east of the Sun in degrees (0 .. 360).
double astro_moon_elongation(time_t utc);
#endif
