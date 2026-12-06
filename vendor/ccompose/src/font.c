/* font.c: loaded fonts and the global text style. */

#include <stdlib.h>
#include <string.h>

#include "internal.h"

CC_Color cc__font_global_color = {255.0f, 255.0f, 255.0f, 255.0f};
int cc__font_global_id = 0;
int cc__font_global_size = CC_DEFAULT_FONT_SIZE;

#define CC_FONT_ATLAS_STEP 16

void cc__font_wanted_sizes(Clay_RenderCommandArray commands, int *want,
                           int count) {
  for (int32_t i = 0; i < commands.length; ++i) {
    Clay_RenderCommand *cmd = &commands.internalArray[i];
    if (cmd->commandType != CLAY_RENDER_COMMAND_TYPE_TEXT)
      continue;
    int id = cmd->renderData.text.fontId;
    if (id >= count)
      continue;
    int size = cmd->renderData.text.fontSize;
    /* Round up so a size that animates upward does not reload every frame. */
    size = (size + CC_FONT_ATLAS_STEP - 1) / CC_FONT_ATLAS_STEP *
           CC_FONT_ATLAS_STEP;
    if (size > CC_FONT_MAX_ATLAS_SIZE)
      size = CC_FONT_MAX_ATLAS_SIZE;
    if (size > want[id])
      want[id] = size;
  }
}

#ifndef CCOMPOSE_NO_BACKEND

Font cc__fonts[CC_MAX_FONTS];
int cc__font_count = 0;
static char *cc__font_paths[CC_MAX_FONTS];

/* Load a font and give it mipmaps. Text is usually drawn smaller than the
 * atlas, and bilinear sampling of one full-size atlas skips texels when
 * shrinking more than 2x, so strokes break up. Mipmaps let the GPU shrink
 * from a pre-filtered level instead. */
static Font cc__font_load(const char *path, int size) {
  Font f = LoadFontEx(path, size, 0, 400);
  if (f.glyphCount > 0) {
    GenTextureMipmaps(&f.texture);
    SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
  }
  return f;
}

int CC_LoadFont(const char *path, int base_size) {
  if (!cc__initialized || cc__font_count >= CC_MAX_FONTS)
    return -1;
  Font f = cc__font_load(path, base_size);
  if (f.glyphCount == 0) {
    /* Load failed, raylib returns its default font in that case.
     * Don't burn a slot on it. */
    return -1;
  }
  size_t len = strlen(path) + 1;
  char *copy = malloc(len);
  if (!copy) {
    UnloadFont(f);
    return -1;
  }
  memcpy(copy, path, len);
  cc__font_paths[cc__font_count] = copy;
  cc__fonts[cc__font_count] = f;
  return cc__font_count++;
}

bool cc__font_grow(Clay_RenderCommandArray commands) {
  int want[CC_MAX_FONTS] = {0};
  bool changed = false;
  cc__font_wanted_sizes(commands, want, cc__font_count);
  for (int id = 1; id < cc__font_count; ++id) {
    if (!cc__font_paths[id] || want[id] <= cc__fonts[id].baseSize)
      continue;
    Font f = cc__font_load(cc__font_paths[id], want[id]);
    if (f.glyphCount == 0) {
      /* Keep the old atlas and never retry this font. */
      free(cc__font_paths[id]);
      cc__font_paths[id] = NULL;
      continue;
    }
    UnloadFont(cc__fonts[id]);
    cc__fonts[id] = f;
    changed = true;
  }
  return changed;
}

void cc__font_free_paths(void) {
  for (int i = 0; i < CC_MAX_FONTS; ++i) {
    free(cc__font_paths[i]);
    cc__font_paths[i] = NULL;
  }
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
