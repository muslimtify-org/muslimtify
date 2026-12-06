/* progress.c: LinearProgress and CircularProgress. */

#include "internal.h"

#include <math.h>

#ifndef CCOMPOSE_NO_BACKEND
/* Per-frame parameters for CC_CircularProgress. A draw slot's user
 * pointer must stay valid until CC_End(), so the values live in this
 * pool. Reset together with the draw-slot pool. */
typedef struct {
  float value;
  float thickness;
  CC_Color color;
  CC_Color track;
} cc__ring_params;

#define CC_RING_POOL_SIZE 128
static cc__ring_params cc__ring_pool[CC_RING_POOL_SIZE];
static int cc__ring_pool_used = 0;

void cc__progress_reset(void) { cc__ring_pool_used = 0; }
#endif

/* Seconds since startup, the clock for the infinite progress animations.
 * Fixed at 0 in headless builds. */
static float cc__time(void) {
#ifndef CCOMPOSE_NO_BACKEND
  return (float)GetTime();
#else
  return 0.0f;
#endif
}

static CC_Color cc__progress_track(CC_Color fill, CC_Color track) {
  if (track.a != 0)
    return track;
  fill.a *= 0.25f;
  return fill;
}

void CC_LinearProgress(float value, CC_LinearProgressOpts opts) {
  CC_Color fill = (opts.color.a == 0) ? cc__font_global_color : opts.color;
  CC_Color track = cc__progress_track(fill, opts.trackColor);
  if (value < 0.0f)
    CC_RequestFrames(0);
  float start = 0.0f;
  float end = value > 1.0f ? 1.0f : value;
  if (value < 0.0f) {
    /* A segment 30% of the track wide sweeps left to right every 1.5s.
     * The phase overshoots to 1.3 so the segment shrinks out of the
     * right edge instead of needing a clip. */
    float cycles = cc__time() / 1.5f;
    float p = (cycles - (float)(int)cycles) * 1.3f;
    start = p > 0.3f ? p - 0.3f : 0.0f;
    end = p < 1.0f ? p : 1.0f;
  }

  /* The height may be Grow() or Percent(), unknown here, so the pill
   * shape comes from a radius the renderer clamps to half the height. */
  bool layered = cc__layer_begin();
  Clay__OpenElement();
  Clay__ConfigureOpenElement((CC_ElementDeclaration){
      .layout = {.sizing = {.width = cc__axis_or(opts.sizing.width,
                                                 CLAY_SIZING_GROW(0, 0)),
                            .height = cc__axis_or(opts.sizing.height,
                                                  CLAY_SIZING_FIXED(4))},
                 .layoutDirection = CC_LEFT_TO_RIGHT},
      .backgroundColor = track,
      .cornerRadius = CLAY_CORNER_RADIUS(999)});
  if (start > 0.0f) {
    cc__bare_leaf(
        CC_LEFT_TO_RIGHT,
        (CC_ElementDeclaration){
            .layout = {.sizing = {.width = CLAY_SIZING_PERCENT(start),
                                  .height = CLAY_SIZING_GROW(0, 0)}}});
  }
  if (end > start) {
    cc__bare_leaf(
        CC_LEFT_TO_RIGHT,
        (CC_ElementDeclaration){
            .layout = {.sizing = {.width = CLAY_SIZING_PERCENT(end - start),
                                  .height = CLAY_SIZING_GROW(0, 0)}},
            .backgroundColor = fill,
            .cornerRadius = CLAY_CORNER_RADIUS(999)});
  }
  Clay__CloseElement();
  if (layered)
    Clay__CloseElement();
}

#ifndef CCOMPOSE_NO_BACKEND
static Color cc__to_raylib(CC_Color c) {
  return (Color){(unsigned char)roundf(c.r), (unsigned char)roundf(c.g),
                 (unsigned char)roundf(c.b), (unsigned char)roundf(c.a)};
}

static void cc__paint_ring(CC_BoundingBox bb, void *user) {
  cc__ring_params *r = (cc__ring_params *)user;
  Vector2 center = {bb.x + bb.width / 2.0f, bb.y + bb.height / 2.0f};
  float outer = (bb.width < bb.height ? bb.width : bb.height) / 2.0f;
  float inner = outer > r->thickness ? outer - r->thickness : 0.0f;
  /* raylib angles are degrees, 0 at 3 o'clock, growing clockwise. */
  float start = -90.0f;
  float sweep = 360.0f * r->value;
  if (r->value < 0.0f) {
    /* A 90 degree arc that turns once per second. */
    float turns = cc__time();
    start += 360.0f * (turns - (float)(int)turns);
    sweep = 90.0f;
  }
  DrawRing(center, inner, outer, 0.0f, 360.0f, 64, cc__to_raylib(r->track));
  if (sweep > 0.0f) {
    DrawRing(center, inner, outer, start, start + sweep, 64,
             cc__to_raylib(r->color));
  }
}
#endif

void CC_CircularProgress(float value, CC_CircularProgressOpts opts) {
  if (value < 0.0f)
    CC_RequestFrames(0);
  CC_ElementDeclaration decl = {
      .layout = {.sizing = {.width = cc__axis_or(opts.sizing.width,
                                                 CLAY_SIZING_FIXED(40)),
                            .height = cc__axis_or(opts.sizing.height,
                                                  CLAY_SIZING_FIXED(40))}}};
#ifndef CCOMPOSE_NO_BACKEND
  if (cc__ring_pool_used < CC_RING_POOL_SIZE) {
    cc__ring_params *r = &cc__ring_pool[cc__ring_pool_used++];
    r->value = value > 1.0f ? 1.0f : value;
    r->thickness = opts.thickness > 0.0f ? opts.thickness : 4.0f;
    r->color = (opts.color.a == 0) ? cc__font_global_color : opts.color;
    r->track = cc__progress_track(r->color, opts.trackColor);
    decl.custom.customData = CC_AcquireDrawSlot(cc__paint_ring, r);
  }
#else
  (void)value;
#endif
  cc__leaf(CC_LEFT_TO_RIGHT, decl);
}
