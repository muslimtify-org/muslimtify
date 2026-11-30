#ifndef MUSLIMTIFY_GUI_SKY_DIAL_H
#define MUSLIMTIFY_GUI_SKY_DIAL_H

#include "theme/theme.h"
#include <stdbool.h>
#include <time.h>

typedef struct {
  double lat, lon, utc_offset_hours;
  time_t now;            // UTC
  int prayer_minutes[5]; // local minutes of day, -1 when invalid
  int next;              // index of the next prayer, -1 none
} SkyDialInput;

// Load the shader and a 1x1 white texture. False on failure.
bool sky_dial_init(void);
bool sky_dial_ok(void);
void sky_dial_shutdown(void);
// The largest size whose dial and labels fit in a w x h box.
float sky_dial_fit(const Theme *t, float w, float h);
// Declares a Draw element, padded for its labels, of size x size and the label overlays.
void ui_sky_dial(
    const Theme *t, const char *id, float size, const SkyDialInput *in, const char *const labels[5],
    const char *const times[5], const char *const rules[5]
);

#endif
