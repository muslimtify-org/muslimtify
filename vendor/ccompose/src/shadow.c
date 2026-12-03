/* shadow.c: the per-frame pool behind Shadow(). Not backend specific, so
 * headless tests can inspect the emitted CUSTOM commands. */

#include "internal.h"

static CC_ShadowSlot cc__shadow_pool[CC_SHADOW_POOL_SIZE];
static int cc__shadow_pool_used = 0;

void cc__shadow_reset(void) { cc__shadow_pool_used = 0; }

CC_CustomElementConfig CC_Shadow(CC_ShadowOpts opts) {
  if (cc__shadow_pool_used >= CC_SHADOW_POOL_SIZE)
    return (CC_CustomElementConfig){0};
  if (opts.blur < 0.0f)
    opts.blur = 0.0f;
  if (opts.color.a == 0)
    opts.color = (CC_Color){0, 0, 0, 64};
  CC_ShadowSlot *s = &cc__shadow_pool[cc__shadow_pool_used++];
  s->_tag = CC_SHADOW_TAG;
  s->opts = opts;
  return (CC_CustomElementConfig){.customData = s};
}
