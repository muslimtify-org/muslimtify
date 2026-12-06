/* ccompose/stepper.h: Stepper, a number stepper with minus and plus buttons.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_STEPPER_H
#define CCOMPOSE_STEPPER_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Stepper - a minus button, the value as text and a plus button in a row.
 *
 *     static int count = 1;
 *     if (Stepper("count", &count))
 *       resize(count);
 *     Stepper("qty", &qty, .min = 1, .max = 99, .step = 5,
 *             .buttonColor = COLOR_ACCENT);
 *
 * A press on minus lowers *value by step, a press on plus raises it, and
 * the call returns true on that frame when the value changed, false on
 * every other. The caller owns the int. A NULL value draws 0 and never
 * changes.
 *
 * Bounds: when min or max is non-zero the value is clamped to
 * [min, max], so leaving both at 0 means unbounded. A press that cannot
 * move the value, at a bound or at the int range, returns false.
 *
 * The row carries id, and the buttons are opened with CC_OpenButton, so
 * they get Button's hover and press feedback, with the ids "<id>.dec"
 * and "<id>.inc". CC_Hovered(CC_IdF("%s.inc", "count")) works.
 *
 * Every field left zero gets the default in its comment. The press is
 * read from Clay's pointer state, which the raylib backend feeds each
 * frame, so headless apps and tests drive it with Clay_SetPointerState.
 *
 * The value text is formatted into a fixed ring of 128 buffers, so at
 * most 128 steppers can be drawn in one frame. */
typedef struct {
  int min;                  /* lower bound. Both 0 means unbounded. */
  int max;                  /* upper bound. Both 0 means unbounded. */
  int step;                 /* amount per press. Default 1. */
  CC_Sizing sizing;         /* width Fit(), height Fixed(32). */
  float buttonWidth;        /* width of each button. Default 32. */
  uint16_t fontId;          /* default the global font. */
  uint16_t fontSize;        /* default the global font size. */
  uint16_t padding;         /* horizontal padding around the value. 12. */
  float cornerRadius;       /* track and buttons. Default 6. */
  CC_Color color;           /* track. Default transparent. */
  CC_Color buttonColor;     /* buttons. Default transparent. */
  CC_Color textColor;       /* value. Defaults to the global font color. */
  CC_Color buttonTextColor; /* "-" and "+". Defaults to textColor. */
} CC_StepperOpts;

bool CC_Stepper(const char *id, int *value, CC_StepperOpts opts);

#define Stepper(id, value, ...)                                                \
  CC_Stepper((id), (value), (CC_StepperOpts){__VA_ARGS__})

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_STEPPER_H */
