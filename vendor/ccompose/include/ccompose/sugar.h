/* ccompose/sugar.h: Sizing, padding, border, radius, color, alignment, floating
 * and clip shorthands. Part of ccompose, include "ccompose.h" for the whole
 * API. */

#ifndef CCOMPOSE_SUGAR_H
#define CCOMPOSE_SUGAR_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Sugar — sizing, padding, color, alignment
 * =========================================================================
 *
 * Shorter aliases for Clay's CLAY_* macros. Every one of these expands to
 * an expression of the right Clay type, so they can be used anywhere
 * Clay expects them (including inside raw CLAY() blocks).
 */

/* ------- Sizing ---------------------------------------------------------
 *
 * Used as the `.width` / `.height` of a `CC_Sizing`, e.g.
 *
 *     .layout = { .sizing = { Grow(), Fixed(240) } }
 *
 *   Fit()        — shrink-wrap around children (the Clay default).
 *                  An element with Fit on both axes will be just big
 *                  enough to contain its children + padding.
 *
 *   Grow()       — consume all remaining space along this axis, shared
 *                  proportionally with sibling Grow()s. Acts like CSS
 *                  `flex: 1`. Most "fill the screen" containers use
 *                  `.sizing = { Grow(), Grow() }`.
 *
 *   Fixed(n)     — exactly n pixels on this axis. Use for sidebars,
 *                  toolbars, avatars, anything with a hard size.
 *
 *   Percent(p)   — p * parent-size, where p is a float in [0.0, 1.0].
 *                  Clay errors out for values outside this range, so
 *                  0.5f is half the parent, not 50.
 */
#define Fit() CLAY_SIZING_FIT(0, 0)
#define Grow() CLAY_SIZING_GROW(0, 0)
#define Fixed(n) CLAY_SIZING_FIXED(n)
#define Percent(p) CLAY_SIZING_PERCENT(p)

/* Bounded variants. A max of 0 means no upper limit.
 *
 *   GrowMinMax(min, max) — Grow(), but never below min or above max px.
 *                          A column that shares width but keeps a minimum.
 *   FitMinMax(min, max)  — Fit(), but never below min or above max px.
 *                          FitMinMax(h, 0) keeps a pill at least as wide
 *                          as it is tall.
 */
#define GrowMinMax(min, max) CLAY_SIZING_GROW((min), (max))
#define FitMinMax(min, max) CLAY_SIZING_FIT((min), (max))

/* Sizing struct sugar — collapses `.sizing = { Grow(), Grow() }` to
 * `SizingAll(Grow())` for the common both-axes-same case.
 *
 *   SizingAll(s)            — both width and height use sizing s.
 *   SizingOnly(.width = ..., .height = ...) — designated init;
 *                             unspecified axis defaults to Fit().
 */
#define SizingAll(s) ((CC_Sizing){(s), (s)})
#define SizingOnly(...) ((CC_Sizing){__VA_ARGS__})

/* ------- Padding --------------------------------------------------------
 *
 * Used as the `.padding` of a `CC_LayoutConfig`. Inspired by Flutter's
 * EdgeInsets — three helpers cover every shape:
 *
 *   PadAll(n)              — n pixels on all four sides.
 *   PadSymmetric(h, v)     — h on left/right, v on top/bottom.
 *   PadOnly(.left = 8,     — designated init; unspecified sides default
 *           .top  = 4)       to 0. Use for arbitrary per-side padding.
 *
 * Padding stacks inside the element's bounding box — it eats into the
 * available space for children, it does not grow the box.
 */
#define PadAll(n) CLAY_PADDING_ALL(n)
#define PadSymmetric(h, v) ((CC_Padding){(h), (h), (v), (v)})
#define PadOnly(...) ((CC_Padding){__VA_ARGS__})

/* ------- Border width ---------------------------------------------------
 *
 * Used as the `.width` of a `CC_BorderElementConfig`. Same three-helper
 * shape as padding, plus a `.betweenChildren` slot that Clay uses to
 * draw dividers between siblings along the parent's layout direction.
 *
 *   BorderAll(n)           — n pixels on all four sides, no
 *                            between-children divider.
 *   BorderSymmetric(h, v)  — h on left/right, v on top/bottom, no
 *                            between-children divider.
 *   BorderOnly(.left = 1,  — designated init; unspecified default to 0.
 *              .betweenChildren = 1)
 *
 * Color is set separately on the same `.border` config:
 *
 *     .border = { .color = COLOR_BORDER, .width = BorderAll(1) }
 */
#define BorderAll(n) ((CC_BorderWidth){(n), (n), (n), (n), 0})
#define BorderSymmetric(h, v) ((CC_BorderWidth){(h), (h), (v), (v), 0})
#define BorderOnly(...) ((CC_BorderWidth){__VA_ARGS__})

/* ------- Corner radius -------------------------------------------------
 *
 *   RadiusAll(n)           — all four corners = n. Use large values
 *                            (e.g. 999) for a pill/circle shape.
 *   RadiusTopBottom(t, b)  — top corners = t, bottom corners = b.
 *                            Useful for cards with a rounded top edge
 *                            and a flat bottom.
 *   RadiusLeftRight(l, r)  — left corners = l, right corners = r.
 *   RadiusOnly(.topLeft = 8,
 *              .topRight = 8) — designated init; unspecified corners
 *                            default to 0.
 */
#define RadiusAll(n) CLAY_CORNER_RADIUS(n)
#define RadiusTopBottom(t, b) ((CC_CornerRadius){(t), (t), (b), (b)})
#define RadiusLeftRight(l, r) ((CC_CornerRadius){(l), (r), (l), (r)})
#define RadiusOnly(...) ((CC_CornerRadius){__VA_ARGS__})

/* ------- Color ---------------------------------------------------------
 *
 *   Color(r, g, b, a)      — a CC_Color literal. Channels are 0–255,
 *                            alpha included. Example:
 *                              .backgroundColor = Color(24, 24, 24, 255)
 *
 *   ColorHex(rgb)          — a CC_Color from a 0xRRGGBB hex literal,
 *                            with alpha forced to 255 (fully opaque):
 *                              .backgroundColor = ColorHex(0x1E1E22)
 *
 *   ColorHexA(rgba)        — a CC_Color from a 0xRRGGBBAA hex literal
 *                            that includes the alpha channel in the
 *                            bottom byte:
 *                              .overlayColor = ColorHexA(0x00000020)
 */
#define Color(r, g, b, a) ((CC_Color){(r), (g), (b), (a)})
#define ColorHex(rgb)                                                          \
  ((CC_Color){(float)(((uint32_t)(rgb) >> 16) & 0xFFu),                        \
              (float)(((uint32_t)(rgb) >> 8) & 0xFFu),                         \
              (float)((uint32_t)(rgb) & 0xFFu), 255.0f})
#define ColorHexA(rgba)                                                        \
  ((CC_Color){(float)(((uint32_t)(rgba) >> 24) & 0xFFu),                       \
              (float)(((uint32_t)(rgba) >> 16) & 0xFFu),                       \
              (float)(((uint32_t)(rgba) >> 8) & 0xFFu),                        \
              (float)((uint32_t)(rgba) & 0xFFu)})

/* ------- Child alignment ------------------------------------------------
 *
 * Used as the `.childAlignment` of a CC_LayoutConfig, e.g.
 *
 *     .layout = { .childAlignment = { .x = AlignXCenter(),
 *                                     .y = AlignYCenter() } }
 *
 *   Horizontal (x):  AlignXStart | AlignXCenter | AlignXEnd
 *   Vertical   (y):  AlignYStart | AlignYCenter | AlignYEnd
 *
 * Names are axis-tagged so they can't be silently mixed up — assigning
 * a Y-axis value to `.x` is a compile-time type mismatch.
 *
 * Alignment applies to children as a group along the cross-axis of the
 * parent's layout direction. In a Row, `.y = AlignYCenter()` vertically
 * centers every child; in a Column, `.x = AlignXCenter()` horizontally
 * centers every child.
 */
#define AlignXStart() CLAY_ALIGN_X_LEFT
#define AlignXCenter() CLAY_ALIGN_X_CENTER
#define AlignXEnd() CLAY_ALIGN_X_RIGHT
#define AlignYStart() CLAY_ALIGN_Y_TOP
#define AlignYCenter() CLAY_ALIGN_Y_CENTER
#define AlignYEnd() CLAY_ALIGN_Y_BOTTOM

/* ChildAlign — sugar for the `.childAlignment` field. Designated init
 * so you can set one axis or both:
 *
 *     .layout = { .childAlignment = ChildAlign(.x = AlignXCenter(),
 *                                              .y = AlignYCenter()) }
 *
 * Unspecified axis defaults to the Start of that axis (X = left,
 * Y = top), matching Clay's default.
 */
#define ChildAlign(...) ((CC_ChildAlignment){__VA_ARGS__})

/* ------- Floating shorthands ------------------------------------------
 *
 * Sugar for the two most common `.floating` patterns: overlay anchored
 * to the immediate parent (background image, badge), and overlay
 * anchored to the root (modal, app-level toast).
 *
 *   FloatOnParent(z)  — attach to parent at z-index z.
 *   FloatOnRoot(z)    — attach to root at z-index z.
 *
 * For attach-to-by-id, custom attach points, or offsets, write the
 * literal `CC_FloatingElementConfig` directly.
 */
#define FloatOnParent(z)                                                       \
  ((CC_FloatingElementConfig){.attachTo = CC_ATTACH_TO_PARENT, .zIndex = (z)})
#define FloatOnRoot(z)                                                         \
  ((CC_FloatingElementConfig){.attachTo = CC_ATTACH_TO_ROOT, .zIndex = (z)})

/* ------- Clip viewport shorthands -------------------------------------
 *
 * Sugar for the `.clip` field that turns an element into a scroll
 * viewport on one or both axes.
 *
 *   ClipX(offset)   — horizontal scroll, .childOffset = offset.
 *   ClipY(offset)   — vertical scroll, .childOffset = offset.
 *   ClipXY(offset)  — both axes, .childOffset = offset.
 *
 * `offset` is a CC_Vector2. Pair with a CC_Scroll state and
 * CC_ScrollUpdate to drive the offset from mouse wheel + drag:
 *
 *     CC_ScrollUpdate(&s, "List",
 *                     .vertical = true, .wheel = true, .drag = true);
 *     Column("List", .clip = ClipY(s.offset), ...) { ... }
 */
#define ClipX(offset)                                                          \
  ((CC_ClipElementConfig){.horizontal = true, .childOffset = (offset)})
#define ClipY(offset)                                                          \
  ((CC_ClipElementConfig){.vertical = true, .childOffset = (offset)})
#define ClipXY(offset)                                                         \
  ((CC_ClipElementConfig){                                                     \
      .horizontal = true, .vertical = true, .childOffset = (offset)})

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_SUGAR_H */
