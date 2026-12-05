/* draw.c: the per-frame pool behind Draw / DrawRow / DrawColumn. */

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

#else /* CCOMPOSE_NO_BACKEND */

CC_DrawSlot *CC_AcquireDrawSlot(CC_DrawFn fn, void *user) {
  (void)fn;
  (void)user;
  return NULL;
}

#endif /* CCOMPOSE_NO_BACKEND */
