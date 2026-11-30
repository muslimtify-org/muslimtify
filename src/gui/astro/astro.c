#include "astro/astro.h"
#include <math.h>

#define DEG (3.14159265358979323846 / 180.0)
#define SYNODIC_MONTH 29.530588853
#define NEW_MOON_JD 2451550.1

double astro_julian_day(time_t utc) {
  return (double)utc / 86400.0 + 2440587.5;
}

double astro_sun_altitude(double lat, double lon, time_t utc) {
  double jd = astro_julian_day(utc);
  double d = jd - 2451545.0;
  double g = fmod(357.529 + 0.98560028 * d, 360.0);
  double q = fmod(280.459 + 0.98564736 * d, 360.0);
  double l = q + 1.915 * sin(g * DEG) + 0.020 * sin(2 * g * DEG);
  double e = 23.439 - 0.00000036 * d;
  double ra = atan2(cos(e * DEG) * sin(l * DEG), cos(l * DEG)) / DEG;
  double decl = asin(sin(e * DEG) * sin(l * DEG)) / DEG;
  double gmst = fmod(280.46061837 + 360.98564736629 * d, 360.0);
  double ha = gmst + lon - ra;
  return asin(sin(lat * DEG) * sin(decl * DEG) + cos(lat * DEG) * cos(decl * DEG) * cos(ha * DEG)) /
         DEG;
}

double astro_moon_age(time_t utc) {
  double age = fmod(astro_julian_day(utc) - NEW_MOON_JD, SYNODIC_MONTH);
  return age < 0 ? age + SYNODIC_MONTH : age;
}

double astro_moon_elongation(time_t utc) {
  return astro_moon_age(utc) / SYNODIC_MONTH * 360.0;
}

double astro_moon_illumination(time_t utc) {
  return (1.0 - cos(astro_moon_elongation(utc) * DEG)) / 2.0;
}
