#ifndef MUSLIMTIFY_GUI_SKY_DIAL_H
#define MUSLIMTIFY_GUI_SKY_DIAL_H

#include "theme/theme.h"
#include <ccompose.h>
#include <stdbool.h>
#include <time.h>

typedef struct {
  double lat, lon, utc_offset_hours;
  time_t now;            // UTC
  int prayer_minutes[5]; // local minutes of day, -1 when invalid
  int next;              // index of the next prayer, -1 none
  bool compact;          // labels without their rule line, from sky_dial_fit
} SkyDialInput;

// Load the shader and a 1x1 white texture. False on failure.
bool sky_dial_init(void);
bool sky_dial_ok(void);
void sky_dial_shutdown(void);
// Start a frame: sample the sun for the place and decide how light the sky is. Returns true while
// the sky is dark, which is what Theme.sky_dark should be for this frame. Call before CC_Begin.
bool sky_begin_frame(const Theme *t, double lat, double lon, double utc_offset_hours, time_t now);
// Draw callback for the root element: the sky, the stars, the galaxy and, when ui_sky_dial ran this
// frame, the time ring and the meteor centred on the dial. user may point to a bool: when it is
// false nothing is painted and the element's own background shows.
void sky_paint_backdrop(CC_BoundingBox bb, void *user);
// The largest size whose dial and labels fit in a w x h box. When full labels would leave the dial
// smaller than the compact threshold, it sizes for compact labels, which drop the rule line, and
// sets *compact.
float sky_dial_fit(const Theme *t, float w, float h, bool *compact);
// Reserves a size x size box, padded for its labels, that the backdrop centres the ring on.
// Returns the index of the prayer whose label was clicked this frame, or -1.
int ui_sky_dial(
    const Theme *t, const char *id, float size, const SkyDialInput *in, const char *const labels[5],
    const char *const times[5], const char *const rules[5]
);

#endif
