/* image.c: texture loading and the per-frame CC_ImageRef pool. */

#include "internal.h"

#ifndef CCOMPOSE_NO_BACKEND

/* ImgFill/Fit/Crop hand out slots from this pool so the pointer they
 * return outlives the call-site block scope that a compound literal would
 * give them. Reset by CC_Begin() at the top of every frame. */
#define CC_IMAGE_REF_POOL_SIZE 128
static CC_ImageRef cc__image_ref_pool[CC_IMAGE_REF_POOL_SIZE];
static int cc__image_ref_pool_used = 0;

void cc__image_reset(void) { cc__image_ref_pool_used = 0; }

CC_ImageRef *CC_AcquireImageRef(Texture2D *texture, CC_ImageScale scale) {
  if (cc__image_ref_pool_used >= CC_IMAGE_REF_POOL_SIZE)
    return NULL;
  CC_ImageRef *r = &cc__image_ref_pool[cc__image_ref_pool_used++];
  r->texture = texture;
  r->scale = scale;
  return r;
}

Texture2D CC_LoadImage(const char *path) { return LoadTexture(path); }

void CC_UnloadImage(Texture2D texture) { UnloadTexture(texture); }

#endif /* CCOMPOSE_NO_BACKEND */
