/* font.c: loaded fonts and the global text style. */

#include "internal.h"

CC_Color cc__font_global_color = {255.0f, 255.0f, 255.0f, 255.0f};
int cc__font_global_id = 0;
int cc__font_global_size = CC_DEFAULT_FONT_SIZE;

#ifndef CCOMPOSE_NO_BACKEND

Font cc__fonts[CC_MAX_FONTS];
int cc__font_count = 0;

int CC_LoadFont(const char *path, int base_size) {
  if (!cc__initialized || cc__font_count >= CC_MAX_FONTS)
    return -1;
  Font f = LoadFontEx(path, base_size, 0, 400);
  if (f.glyphCount == 0) {
    /* Load failed — raylib returns its default font in that case.
     * Don't burn a slot on it. */
    return -1;
  }
  /* Text is usually drawn smaller than base_size. Bilinear sampling of one
   * full-size atlas skips texels when shrinking more than 2x, so strokes break
   * up. Mipmaps let the GPU shrink from a pre-filtered level instead. */
  GenTextureMipmaps(&f.texture);
  SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
  cc__fonts[cc__font_count] = f;
  return cc__font_count++;
}

int CC_GetGlobalFontId(void) {
  return (cc__font_global_id >= 0) ? cc__font_global_id : 0;
}

#else /* CCOMPOSE_NO_BACKEND */

int CC_LoadFont(const char *path, int base_size) {
  (void)path;
  (void)base_size;
  return -1;
}

int CC_GetGlobalFontId(void) { return cc__font_global_id; }

#endif /* CCOMPOSE_NO_BACKEND */

int CC_InitFont(int fontId, int base_size) {
#ifndef CCOMPOSE_NO_BACKEND
  /* Reject ids that were never handed out by CC_LoadFont — the renderer
   * indexes the font array with this value. */
  if (fontId < 0 || fontId >= cc__font_count)
    return -1;
#else
  /* No fonts are ever loaded here, so the only bound is what Clay's
   * uint16_t fontId field can carry. */
  if (fontId < 0 || fontId > UINT16_MAX)
    return -1;
#endif
  cc__font_global_id = fontId;
  if (base_size > 0)
    cc__font_global_size = base_size;
  return fontId;
}

int CC_GetGlobalFontSize(void) { return cc__font_global_size; }

int CC_SetGlobalFontColor(CC_Color color) {
  cc__font_global_color = color;
  return 0;
}

CC_Color CC_GetGlobalFontColor(void) { return cc__font_global_color; }
