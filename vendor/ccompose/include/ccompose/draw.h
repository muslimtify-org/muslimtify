/* ccompose/draw.h: Draw / DrawRow / DrawColumn: user paint callbacks sized by
 * layout. Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_DRAW_H
#define CCOMPOSE_DRAW_H

#include "ccompose/element.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Callback signature for Draw / DrawRow / DrawColumn elements.
 *
 *   bb   — the bounding box Clay computed for the element, in screen
 *          pixels (top-left origin, y grows down). Use bb.x / bb.y /
 *          bb.width / bb.height to position raylib primitives.
 *   user — the opaque context pointer you passed to the macro. Typically
 *          a struct of per-draw state (colors, counters, animation
 *          phase, etc.). May be NULL if the callback doesn't need any. */
typedef void (*CC_DrawFn)(CC_BoundingBox bb, void *user);

/* One entry in ccompose's per-frame draw-slot pool. Constructed by
 * CC_AcquireDrawSlot and stashed in a Clay element's .custom.customData.
 * The patched raylib renderer checks `_tag` to distinguish ccompose
 * slots from other users of the CUSTOM render command channel (e.g.
 * the vendored 3D-model demo); don't set it yourself. */
typedef struct {
  int _tag;
  CC_DrawFn fn;
  void *user;
} CC_DrawSlot;

/* Acquire a CC_DrawSlot from ccompose's per-frame pool. The pool resets
 * at the start of every CC_Begin(), so the returned pointer is valid
 * until the next frame starts — which is exactly when the renderer stops
 * reading it. Returns NULL if the pool is full (CC_DRAW_POOL_SIZE entries
 * per frame); in that case the Draw element renders nothing.
 *
 * The Draw / DrawRow / DrawColumn macros wrap this — prefer them at call
 * sites. Call this directly only when attaching a draw callback to a
 * container created with a non-Draw macro (e.g. Element with a runtime
 * direction):
 *
 *     Element(direction, "canvas",
 *             .layout = {.sizing = {Grow(), Fixed(200)}},
 *             .custom = {.customData =
 *                            CC_AcquireDrawSlot(paint_fn, &state)}) {}
 */
CC_DrawSlot *CC_AcquireDrawSlot(CC_DrawFn fn, void *user);

/* Draw helpers, for use inside Draw callbacks so simple custom drawing needs
 * no raylib calls and no hand-written colour conversion. In headless builds
 * (CCOMPOSE_NO_BACKEND) they do nothing.
 *
 *   CC_FillRect         fills bb with color.
 *   CC_FillRoundedRect  fills bb with each corner's own radius, each clamped
 *                       to half the shorter side.
 *   CC_FillArc          fills a ring segment. Angles are in degrees, 0 points
 *                       right, positive turns clockwise on screen. An
 *                       inner_radius of 0 gives a pie slice.
 *   CC_StrokeLine       draws a line of the given thickness. */
void CC_FillRect(CC_BoundingBox bb, CC_Color color);
void CC_FillRoundedRect(CC_BoundingBox bb, CC_CornerRadius radius,
                        CC_Color color);
void CC_FillArc(CC_Vector2 center, float inner_radius, float outer_radius,
                float start_deg, float end_deg, CC_Color color);
void CC_StrokeLine(CC_Vector2 from, CC_Vector2 to, float thickness,
                   CC_Color color);

#ifndef CCOMPOSE_NO_BACKEND
/* Convert a CC_Color (float channels 0 to 255) to raylib's Color. Each
 * channel is clamped to 0..255 and rounded to the nearest integer. Only
 * available with the raylib backend. */
static inline Color CC_ToRaylibColor(CC_Color c) {
  float in[4] = {c.r, c.g, c.b, c.a};
  unsigned char out[4];
  for (int i = 0; i < 4; i++) {
    float v = in[i] > 0.0f ? in[i] : 0.0f;
    v = v < 255.0f ? v : 255.0f;
    out[i] = (unsigned char)(v + 0.5f);
  }
  return (Color){out[0], out[1], out[2], out[3]};
}
#endif

/* Draw / DrawRow / DrawColumn — layout elements whose computed bounding
 * box is handed to a user callback, so you can issue arbitrary raylib
 * draw calls positioned and sized by Clay.
 *
 * The callback has the signature:
 *
 *     void paint(CC_BoundingBox bb, void *user);
 *
 * It fires once per frame, inline at this element's position in the
 * render command stream (so children stack on top, and siblings rendered
 * after still paint on top). `user` is the opaque context pointer you
 * passed to the macro — it must stay valid until the end of CC_End().
 *
 * Three flavors differ only in child layout direction:
 *     Draw        — top-to-bottom (same as Column).
 *     DrawRow     — left-to-right (same as Row).
 *     DrawColumn  — top-to-bottom (same as Column).
 *
 * Leaf form (no children):
 *     Draw("canvas", paint_fn, &state,
 *          .layout = {.sizing = {Grow(), Fixed(200)}},
 *          .cornerRadius = RadiusAll(8));
 *
 * Block form (children stack on top of the callback's output):
 *     Draw("canvas", paint_fn, &state, .layout = {...}) {
 *         Text("Overlay", .fontSize = 20);
 *     }
 *
 * `.custom` is assigned last inside the macro, so a user-supplied
 * `.custom = {...}` field is silently overwritten — the slot owns
 * that channel. Don't pass your own `.custom`.
 *
 * Slot storage is a fixed-size per-frame pool (see CC_AcquireDrawSlot).
 * No heap allocation, auto-reset every CC_Begin(). */
#define Draw(id_literal, fn_, user_, ...)                                      \
  Column((id_literal), __VA_ARGS__,                                            \
         .custom = {.customData = CC_AcquireDrawSlot((fn_), (user_))})

#define DrawRow(id_literal, fn_, user_, ...)                                   \
  Row((id_literal), __VA_ARGS__,                                               \
      .custom = {.customData = CC_AcquireDrawSlot((fn_), (user_))})

#define DrawColumn(id_literal, fn_, user_, ...)                                \
  Column((id_literal), __VA_ARGS__,                                            \
         .custom = {.customData = CC_AcquireDrawSlot((fn_), (user_))})

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_DRAW_H */
