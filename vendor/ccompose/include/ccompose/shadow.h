/* ccompose/shadow.h: Shadow(): drop shadow behind an element.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_SHADOW_H
#define CCOMPOSE_SHADOW_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Shadow — a drop shadow behind an element, set through its .custom
 * field. The shadow follows the element's own .cornerRadius.
 *
 *     Column("card", .backgroundColor = ColorHex(0x2A2D34),
 *            .cornerRadius = RadiusAll(8),
 *            .custom = Shadow(.offset = {0, 4}, .blur = 12)) { ... }
 *
 * The raylib renderer fakes the blur with 8 rounded rectangles that grow
 * and fade, so it needs no shader and works on desktop and web. Other
 * renderers see a CUSTOM command tagged CC_SHADOW_TAG and may skip it.
 *
 * One element holds one .custom value, so an element can't have both a
 * shadow and a Draw callback. Wrap the drawn element in a parent that
 * carries the shadow instead.
 *
 * Shadow data lives in a per-frame pool of CC_SHADOW_POOL_SIZE entries,
 * reset by CC_Begin(). When the pool is full Shadow() returns
 * {.customData = NULL} and the element has no shadow. */
typedef struct {
  CC_Vector2 offset; /* shift in px, {0, 4} drops the shadow down. */
  float blur;        /* soft edge width in px. 0 = hard edge. Negative = 0. */
  float spread;      /* grows (+) or shrinks (-) the shadow before blur. */
  CC_Color color;    /* alpha 0 means the default Color(0, 0, 0, 64). */
} CC_ShadowOpts;

/* What a Shadow() customData points to. The renderer checks _tag. */
#define CC_SHADOW_TAG (-2)
#define CC_SHADOW_POOL_SIZE 128
typedef struct {
  int _tag;
  CC_ShadowOpts opts;
} CC_ShadowSlot;

CC_CustomElementConfig CC_Shadow(CC_ShadowOpts opts);

#define Shadow(...) CC_Shadow((CC_ShadowOpts){__VA_ARGS__})

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_SHADOW_H */
