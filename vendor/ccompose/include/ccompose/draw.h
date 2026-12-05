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
