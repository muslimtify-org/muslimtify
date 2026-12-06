/* ccompose/text.h: Fonts, global text style and the Text() leaf.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_TEXT_H
#define CCOMPOSE_TEXT_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Load a font file into a new slot. Returns the fontId to pass to
 * Text(.fontId = ..., .fontSize = ...), or -1 if the font couldn't be
 * loaded (raylib returns its default font on failure; we don't burn a
 * slot on that). Must be called AFTER CC_Init() so raylib has an active
 * GL context. The default raylib font is always present at id 0, so you
 * never need to load a font at all for basic rendering.
 *
 * Loaded fonts are automatically unloaded by CC_Shutdown(). Up to
 * CC_MAX_FONTS (16) custom slots are available.
 *
 * The glyph atlas is mipmapped and sampled trilinearly, so one font
 * loaded at the largest size you draw stays clean at smaller sizes.
 * Text drawn larger than base_size rebuilds the atlas at the drawn size rounded
 * up to a multiple of 16, up to CC_FONT_MAX_ATLAS_SIZE, so it stays sharp. Font
 * 0, raylib's bitmap default, is never rebuilt.
 *
 * Example:
 *
 *     int FONT_TITLE = CC_LoadFont("resources/Roboto-Bold.ttf", 48);
 *     ...
 *     Text("Big title",
 *          .fontId   = FONT_TITLE,
 *          .fontSize = 48,
 *          .textColor = Color(255, 255, 255, 255));
 */
int CC_LoadFont(const char *path, int base_size);

/* Largest atlas size, in pixels, a loaded font is rebuilt at. */
#define CC_FONT_MAX_ATLAS_SIZE 128

/* Make an already-loaded font the global default text font, and set the
 * global default text size.
 *
 * Pass a fontId returned by CC_LoadFont() (or 0 for the raylib default
 * font). Text() / TextN() use these defaults whenever the call does not
 * explicitly choose a non-zero .fontId / .fontSize:
 *
 *   int body = CC_LoadFont("resources/Inter-Regular.ttf", 28);
 *   CC_InitFont(body, 28);
 *
 *   Text("A");                                  // body font, size 28
 *   Text("B", .fontSize = 16);                  // body font, size 16
 *   Text("C", .fontId = TITLE_ID);              // explicit override
 *   Text("D", .fontId = 0);                     // also uses global font
 *
 * base_size <= 0 leaves the global text size unchanged; it starts at
 * CC_DEFAULT_FONT_SIZE (16).
 *
 * Returns:
 *   - fontId on success
 *   - -1 if fontId was never handed out by CC_LoadFont (globals are left
 *     unchanged)
 *
 * Works in headless mode (CCOMPOSE_NO_BACKEND) — the ids and sizes flow
 * into emitted render commands either way; only the bounds check differs
 * (no fonts are ever loaded, so any id Clay's uint16_t fontId field can
 * carry is accepted).
 */
int CC_InitFont(int fontId, int base_size);

/* Returns the currently configured global text font id.
 * Defaults to 0 (raylib default font). */
int CC_GetGlobalFontId(void);

/* Returns the currently configured global text size.
 * Defaults to CC_DEFAULT_FONT_SIZE (16). */
int CC_GetGlobalFontSize(void);

/* Set the project-wide default text color used by every Text(...)
 * element that does not specify its own .textColor. Defaults to
 * ColorHex(0xFFFFFF) (opaque white) at startup.
 *
 *   CC_SetGlobalFontColor(ColorHex(0xDCDCDC));
 *   Text("status", .fontSize = 14);  // renders with the global color
 *   Text("error",  .fontSize = 14,
 *        .textColor = Color(230, 80, 80, 255));  // per-call override
 *
 * Returns 0. Safe to call before or after CC_Init(); the value is
 * stored in a file-scope static and read at every Text() expansion.
 * Works identically in headless mode — the color flows into emitted
 * text render commands either way. */
int CC_SetGlobalFontColor(CC_Color color);

/* Returns the currently configured global text color. */
CC_Color CC_GetGlobalFontColor(void);

/* =========================================================================
 * Text
 * =========================================================================
 *
 * Leaf element — not a scoped block. Text() takes a string and a
 * `CC_TextElementConfig` literal with the text style:
 *
 *     Text("Hello, world!",
 *          .textColor     = Color(255, 255, 255, 255),
 *          .fontId        = 0,                       // default font
 *          .fontSize      = 14,
 *          .letterSpacing = 0,
 *          .lineHeight    = 0,
 *          .wrapMode      = CLAY_TEXT_WRAP_WORDS,    // default
 *          .textAlignment = CLAY_TEXT_ALIGN_LEFT);   // default
 *
 * See include/clay.h for the full CC_TextElementConfig field list.
 *
 * Clay needs a measure function to know how wide text will render.
 * ccompose installs raylib's Raylib_MeasureText by default, so out of
 * the box Text() works with the built-in raylib font at any size. To
 * use custom fonts:
 *
 *   - Per-call: use CC_LoadFont() and pass the returned id as .fontId.
 *   - Global default: pass the id from CC_LoadFont() to CC_InitFont();
 *     Text calls with omitted (or zero) .fontId will use that global id.
 *
 * Font-id precedence inside Text:
 *   1) if .fontId is non-zero, that explicit value wins
 *   2) otherwise, ccompose injects CC_GetGlobalFontId()
 *   3) if no global font was set, this falls back to 0 (raylib default)
 *
 * Font-size precedence is the same: an explicit non-zero .fontSize wins,
 * otherwise ccompose injects CC_GetGlobalFontSize().
 *
 * Clay does NOT copy the chars — the pointer must remain valid at
 * least until Clay_EndLayout() (i.e. until CC_End() returns). Stack
 * buffers inside the current frame's BuildUI() are fine; pointers to
 * freed memory are not.
 */

#define CC_DEFAULT_FONT_SIZE 16

/* String-literal text. Compile-time length via sizeof. */
static inline CC_TextElementConfig
CC__TextStyleWithGlobalFont(CC_TextElementConfig style) {
  if (style.fontId == 0) {
    int global_font = CC_GetGlobalFontId();
    style.fontId = (uint16_t)((global_font >= 0) ? global_font : 0);
  }

  if (style.fontSize == 0)
    style.fontSize = (uint16_t)CC_GetGlobalFontSize();

  if (style.textColor.a == 0 && style.textColor.r == 0 &&
      style.textColor.g == 0 && style.textColor.b == 0)
    style.textColor = CC_GetGlobalFontColor();

  return style;
}

void CC__Text(CC_String text, CC_TextElementConfig config);

/* Text element. Accepts any C string — length computed via strlen. */
#define Text(str, ...)                                                         \
  CC__Text(CC__Str(str),                                                       \
           CC__TextStyleWithGlobalFont((CC_TextElementConfig){__VA_ARGS__}))

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_TEXT_H */
