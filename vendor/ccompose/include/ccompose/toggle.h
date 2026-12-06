/* ccompose/toggle.h: Toggle switch and Segmented control.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_TOGGLE_H
#define CCOMPOSE_TOGGLE_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Toggle - a pill track with a round knob, on the right when on.
 *
 *     static bool dark = false;
 *     if (Toggle("dark", &dark))
 *       apply_theme(dark);
 *     Toggle("wifi", &wifi, .onColor = COLOR_ACCENT, .width = 52);
 *
 * Flips *on on the frame the pointer is pressed over the track and
 * returns true on that frame, false on every other. The caller owns the
 * state. The track carries the id, so CC_Hovered("dark") works.
 *
 * Every field left zero gets the default in its comment. The press is
 * read from Clay's pointer state, which the raylib backend feeds each
 * frame, so headless apps and tests drive it with Clay_SetPointerState. */
typedef struct {
  float width;        /* track width. Default 44. */
  float height;       /* track height. Default 24. */
  float knobInset;    /* gap between knob and track edge. Default 3. */
  CC_Color onColor;   /* track when on. Defaults to the global font color. */
  CC_Color offColor;  /* track when off. Defaults to onColor at 25% alpha. */
  CC_Color knobColor; /* knob. Default white. */
} CC_ToggleOpts;

bool CC_Toggle(const char *id, bool *on, CC_ToggleOpts opts);

#define Toggle(id, on, ...) CC_Toggle((id), (on), (CC_ToggleOpts){__VA_ARGS__})

/* Segmented - one segment per label in a row, one of them selected.
 *
 *     static const char *const modes[] = {"Day", "Week", "Month"};
 *     static int mode = 0;
 *     if (Segmented("mode", modes, 3, &mode))
 *       reload(mode);
 *     Segmented("mode", modes, 3, &mode, .sizing = {Grow(), Fixed(36)});
 *
 * Sets *selected to the segment pressed this frame and returns true on
 * that frame, false on every other. The row carries id and segment i
 * carries CC_IdI(id, i), so CC_Hovered(CC_IdI("mode", 1)) works. Nothing
 * is drawn when labels is NULL or count is not positive.
 *
 * Every field left zero gets the default in its comment. Headless
 * behaviour is the same as Toggle. */
typedef struct {
  CC_Sizing sizing;           /* width Fit(), height Fixed(32). */
  uint16_t fontId;            /* default the global font. */
  uint16_t fontSize;          /* default the global font size. */
  uint16_t padding;           /* horizontal padding per segment. Default 12. */
  float cornerRadius;         /* track and segments. Default 6. */
  CC_Color color;             /* track. Default transparent. */
  CC_Color selectedColor;     /* selected segment. Global font color. */
  CC_Color textColor;         /* labels. Defaults to the global font color. */
  CC_Color selectedTextColor; /* selected label. Default white. */
} CC_SegmentedOpts;

bool CC_Segmented(const char *id, const char *const *labels, int count,
                  int *selected, CC_SegmentedOpts opts);

#define Segmented(id, labels, count, selected, ...)                            \
  CC_Segmented((id), (labels), (count), (selected),                            \
               (CC_SegmentedOpts){__VA_ARGS__})

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_TOGGLE_H */
