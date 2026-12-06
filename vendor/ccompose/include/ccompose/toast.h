/* ccompose/toast.h: Toast, a short message that hides itself after a set
 * time. Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_TOAST_H
#define CCOMPOSE_TOAST_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Toast - one message at a time, floating at the bottom centre of the
 * window above the rest of the layout.
 *
 * Show it from anywhere, such as a click handler or a CC_Spawn done
 * callback:
 *
 *     CC_ShowToast("Saved", 2.0);
 *
 * and draw it once per frame, anywhere inside the layout:
 *
 *     Toast(.backgroundColor = Color(40, 40, 40, 230),
 *           .textColor       = Color(255, 255, 255, 255));
 *
 * ccompose keeps the message and the deadline, and keeps frames coming
 * until the deadline, so the toast goes away under idle redraw too. */

/* Show `message` for `seconds` (3 when 0 or less). The text is copied, up
 * to 255 bytes. A new call replaces the toast on screen. NULL hides it. */
void CC_ShowToast(const char *message, double seconds);

typedef struct {
  CC_Color backgroundColor; /* defaults to Color(40, 40, 40, 230). */
  CC_Color textColor;       /* defaults to white. */
  uint16_t fontId;          /* 0 uses the global font. */
  uint16_t fontSize;        /* 0 uses the global font size. */
  CC_Padding padding;       /* all zero means 16 left/right, 10 top/bottom. */
  CC_CornerRadius cornerRadius; /* all zero means 8 on every corner. */
  float bottom;   /* gap to the window's bottom edge, default 24. */
  int16_t zIndex; /* default 100. */
} CC_ToastOpts;

/* Draws the toast while it is showing and returns true. Returns false and
 * draws nothing once its time has run out or before any CC_ShowToast. */
bool CC_Toast(CC_ToastOpts opts);

#define Toast(...) CC_Toast((CC_ToastOpts){__VA_ARGS__})

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_TOAST_H */
