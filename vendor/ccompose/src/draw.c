/* draw.c: the per-frame pool behind Draw / DrawRow / DrawColumn, and the
 * draw helpers for their callbacks. */

#include "internal.h"

#ifndef CCOMPOSE_NO_BACKEND

#define CC_DRAW_POOL_SIZE 128
/* Must match CC_DRAW_SLOT_TAG in renderer/raylib/clay_renderer_raylib.c. */
#define CC_DRAW_SLOT_TAG (-1)

static CC_DrawSlot cc__draw_pool[CC_DRAW_POOL_SIZE];
static int cc__draw_pool_used = 0;

void cc__draw_reset(void) { cc__draw_pool_used = 0; }

CC_DrawSlot *CC_AcquireDrawSlot(CC_DrawFn fn, void *user) {
  if (cc__draw_pool_used >= CC_DRAW_POOL_SIZE)
    return NULL;

  CC_DrawSlot *s = &cc__draw_pool[cc__draw_pool_used++];
  s->_tag = CC_DRAW_SLOT_TAG;
  s->fn = fn;
  s->user = user;
  return s;
}

void CC_FillRect(CC_BoundingBox bb, CC_Color color) {
  CC_FillRoundedRect(bb, (CC_CornerRadius){0}, color);
}

void CC_FillRoundedRect(CC_BoundingBox bb, CC_CornerRadius radius,
                        CC_Color color) {
  cc__fill_box(bb, radius, color);
}

void CC_FillArc(CC_Vector2 center, float inner_radius, float outer_radius,
                float start_deg, float end_deg, CC_Color color) {
  /* 0 segments lets raylib pick a count for the radius. */
  DrawRing((Vector2){center.x, center.y}, inner_radius, outer_radius, start_deg,
           end_deg, 0, CC_ToRaylibColor(color));
}

void CC_StrokeLine(CC_Vector2 from, CC_Vector2 to, float thickness,
                   CC_Color color) {
  DrawLineEx((Vector2){from.x, from.y}, (Vector2){to.x, to.y}, thickness,
             CC_ToRaylibColor(color));
}

#else /* CCOMPOSE_NO_BACKEND */

CC_DrawSlot *CC_AcquireDrawSlot(CC_DrawFn fn, void *user) {
  (void)fn;
  (void)user;
  return NULL;
}

void CC_FillRect(CC_BoundingBox bb, CC_Color color) {
  (void)bb;
  (void)color;
}

void CC_FillRoundedRect(CC_BoundingBox bb, CC_CornerRadius radius,
                        CC_Color color) {
  (void)bb;
  (void)radius;
  (void)color;
}

void CC_FillArc(CC_Vector2 center, float inner_radius, float outer_radius,
                float start_deg, float end_deg, CC_Color color) {
  (void)center;
  (void)inner_radius;
  (void)outer_radius;
  (void)start_deg;
  (void)end_deg;
  (void)color;
}

void CC_StrokeLine(CC_Vector2 from, CC_Vector2 to, float thickness,
                   CC_Color color) {
  (void)from;
  (void)to;
  (void)thickness;
  (void)color;
}

#endif /* CCOMPOSE_NO_BACKEND */
