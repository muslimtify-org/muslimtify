/* ccompose.c — implementation for ccompose.h.
 *
 * This file owns:
 *   - Clay's static implementation (via CLAY_IMPLEMENTATION)
 *   - The raylib renderer's implementation (when the raylib backend is on)
 *   - All CC_* lifecycle, element-scope, and font-management functions
 *
 * Compile with:
 *   - -Iinclude       (for ccompose.h + clay.h)
 *   - -Irenderer/raylib (for clay_renderer_raylib.c + its local raylib.h)
 *   - -lraylib -lm    (link)
 *
 * Or just let CMake do it via the `ccompose` target in the top-level
 * CMakeLists.txt.
 */

#define CLAY_IMPLEMENTATION
#include "ccompose.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef CCOMPOSE_NO_BACKEND
/* Clay's raylib renderer is distributed as a .c file that defines the
 * Clay_Raylib_Initialize / Clay_Raylib_Render / Clay_Raylib_Close
 * functions plus the Raylib_MeasureText callback. Including it here
 * puts everything in one TU alongside Clay's own implementation. */
#include "clay_renderer_raylib.c"
#endif

/* ---------- Shared state ---------- */

static void *cc__arena_memory = NULL;
static bool cc__initialized = false;
static Clay_Dimensions cc__viewport = {800.0f, 600.0f};
static void (*cc__error_handler_override)(CC_ErrorData) = NULL;

/* State that is meaningful with or without a renderer — Clay carries
 * these values into the render-command stream regardless of whether
 * anything ends up drawing them. Kept here (not in the raylib block) so
 * headless builds can store and read them too. */
static CC_Color cc__background_color = {0, 0, 0, 255};
static CC_Color cc__font_global_color = {255.0f, 255.0f, 255.0f, 255.0f};
static int cc__font_global_id = 0;
static int cc__font_global_size = CC_DEFAULT_FONT_SIZE;

typedef struct {
  uint32_t hash;
  int32_t length;
  const char *chars;
} CC__InternEntry;

static CC__InternEntry *cc__intern_table = NULL;
static size_t cc__intern_cap = 0;
static size_t cc__intern_count = 0;

static uint32_t cc__intern_hash(const char *s, int32_t length) {
  uint32_t hash = 2166136261u;
  for (int32_t i = 0; i < length; ++i) {
    hash ^= (uint8_t)s[i];
    hash *= 16777619u;
  }
  return hash ? hash : 1u;
}

static void cc__intern_grow(void) {
  size_t new_cap = cc__intern_cap ? (cc__intern_cap * 2u) : 1024u;
  CC__InternEntry *new_table =
      (CC__InternEntry *)calloc(new_cap, sizeof(CC__InternEntry));
  if (new_table == NULL) {
    fprintf(stderr, "ccompose: out of memory growing string intern table\n");
    exit(EXIT_FAILURE);
  }

  for (size_t i = 0; i < cc__intern_cap; ++i) {
    if (cc__intern_table[i].chars == NULL)
      continue;

    size_t slot = (size_t)cc__intern_table[i].hash & (new_cap - 1u);
    while (new_table[slot].chars != NULL) {
      slot = (slot + 1u) & (new_cap - 1u);
    }
    new_table[slot] = cc__intern_table[i];
  }

  free(cc__intern_table);
  cc__intern_table = new_table;
  cc__intern_cap = new_cap;
}

static const char *cc__intern_get_or_add(const char *s, int32_t length) {
  if (cc__intern_cap == 0 ||
      (cc__intern_count + 1u) * 10u >= cc__intern_cap * 7u) {
    cc__intern_grow();
  }

  uint32_t hash = cc__intern_hash(s, length);
  size_t slot = (size_t)hash & (cc__intern_cap - 1u);

  while (cc__intern_table[slot].chars != NULL) {
    CC__InternEntry *entry = &cc__intern_table[slot];
    if (entry->hash == hash && entry->length == length &&
        memcmp(entry->chars, s, (size_t)length) == 0) {
      return entry->chars;
    }
    slot = (slot + 1u) & (cc__intern_cap - 1u);
  }

  char *copy = (char *)malloc((size_t)length + 1u);
  if (copy == NULL) {
    fprintf(stderr, "ccompose: out of memory interning string\n");
    exit(EXIT_FAILURE);
  }
  memcpy(copy, s, (size_t)length);
  copy[length] = '\0';

  cc__intern_table[slot] =
      (CC__InternEntry){.hash = hash, .length = length, .chars = copy};
  cc__intern_count++;
  return copy;
}

static void cc__intern_shutdown(void) {
  if (cc__intern_table == NULL)
    return;

  for (size_t i = 0; i < cc__intern_cap; ++i) {
    if (cc__intern_table[i].chars != NULL) {
      free((void *)cc__intern_table[i].chars);
    }
  }

  free(cc__intern_table);
  cc__intern_table = NULL;
  cc__intern_cap = 0;
  cc__intern_count = 0;
}

static void cc__default_error_handler(CC_ErrorData error) {
  fprintf(stderr, "ccompose/clay error: %.*s\n", (int)error.errorText.length,
          error.errorText.chars);
}

/* ---------- Backend: raylib ---------- */

#ifndef CCOMPOSE_NO_BACKEND

#define CC_MAX_FONTS 16
static Font cc__fonts[CC_MAX_FONTS];
static int cc__font_count = 0;

/* Per-frame pool of CC_ImageRef slots. ImgFill/Fit/Crop hand out slots
 * from this pool so the pointer they return outlives the call-site
 * block scope that a compound literal would give them. Reset by
 * CC_Begin() at the top of every frame. */
#define CC_IMAGE_REF_POOL_SIZE 128
static CC_ImageRef cc__image_ref_pool[CC_IMAGE_REF_POOL_SIZE];
static int cc__image_ref_pool_used = 0;

CC_ImageRef *CC_AcquireImageRef(Texture2D *texture, CC_ImageScale scale) {
  if (cc__image_ref_pool_used >= CC_IMAGE_REF_POOL_SIZE)
    return NULL;
  CC_ImageRef *r = &cc__image_ref_pool[cc__image_ref_pool_used++];
  r->texture = texture;
  r->scale = scale;
  return r;
}

#define CC_DRAW_POOL_SIZE 128
#define CC_DRAW_SLOT_TAG (-1)

static CC_DrawSlot cc__draw_pool[CC_DRAW_POOL_SIZE];
static int cc__draw_pool_used = 0;

/* Per-frame parameters for CC_CircularProgress. A draw slot's user
 * pointer must stay valid until CC_End(), so the values live in this
 * pool. Reset together with the draw-slot pool. */
typedef struct {
  float value;
  float thickness;
  CC_Color color;
  CC_Color track;
} cc__ring_params;

static cc__ring_params cc__ring_pool[CC_DRAW_POOL_SIZE];
static int cc__ring_pool_used = 0;
static int cc__window_width = 800;
static int cc__window_height = 600;
static const char *cc__window_title = "ccompose";
static unsigned int cc__window_flags =
    FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT;

void CC_SetWindow(int width, int height, const char *title) {
  cc__window_width = width;
  cc__window_height = height;
  if (title)
    cc__window_title = title;
}

void CC_SetWindowFlags(unsigned int raylib_flags) {
  cc__window_flags = raylib_flags;
}

void CC_SetBackground(CC_Color color) { cc__background_color = color; }

int CC_GetGlobalFontId(void) {
  return (cc__font_global_id >= 0) ? cc__font_global_id : 0;
}

int CC_SetGlobalFontColor(CC_Color color) {
  cc__font_global_color = color;
  return 0;
}

CC_Color CC_GetGlobalFontColor(void) { return cc__font_global_color; }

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

Texture2D CC_LoadImage(const char *path) { return LoadTexture(path); }

void CC_UnloadImage(Texture2D texture) { UnloadTexture(texture); }

static void cc__backend_init(void) {
  Clay_Raylib_Initialize(cc__window_width, cc__window_height, cc__window_title,
                         cc__window_flags);
  SetExitKey(KEY_NULL); /* Escape blurs a text field, it must not quit. */
  cc__fonts[0] = GetFontDefault();
  cc__font_count = 1;
  cc__font_global_id = 0;
  cc__viewport =
      (Clay_Dimensions){(float)GetScreenWidth(), (float)GetScreenHeight()};
}

static void cc__backend_after_clay_init(void) {
  Clay_SetMeasureTextFunction(Raylib_MeasureText, cc__fonts);
}

static void cc__backend_begin_frame(void) {
  Clay_SetLayoutDimensions(
      (Clay_Dimensions){(float)GetScreenWidth(), (float)GetScreenHeight()});
  Vector2 mouse = GetMousePosition();
  Clay_SetPointerState((Clay_Vector2){mouse.x, mouse.y},
                       IsMouseButtonDown(MOUSE_BUTTON_LEFT));
  Vector2 wheel = GetMouseWheelMoveV();
  Clay_UpdateScrollContainers(true, (Clay_Vector2){wheel.x, wheel.y},
                              GetFrameTime());
  cc__draw_pool_used = 0;
  cc__ring_pool_used = 0;
}

static void cc__backend_end_frame(Clay_RenderCommandArray commands) {
  BeginDrawing();
  ClearBackground((Color){
      (unsigned char)cc__background_color.r,
      (unsigned char)cc__background_color.g,
      (unsigned char)cc__background_color.b,
      (unsigned char)cc__background_color.a,
  });
  Clay_Raylib_Render(commands, cc__fonts);
  EndDrawing();
}

static void cc__backend_shutdown(void) {
  for (int i = 1; i < cc__font_count; ++i) {
    UnloadFont(cc__fonts[i]);
  }
  cc__font_count = 0;
  cc__font_global_id = 0;
  Clay_Raylib_Close();
}

bool CC_Running(void) { return !WindowShouldClose(); }

bool CC__MousePressedThisFrame(void) {
  return IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void CC__ScrollUpdate(CC_Scroll *s, const char *id, CC_ScrollConfig cfg) {
  if (!s || !id)
    return;
  float speed = cfg.wheelSpeed > 0.0f ? cfg.wheelSpeed : 40.0f;

  Clay_ElementId eid = CC_SID(CC__Str(id));
  bool hovered = Clay_PointerOver(eid);

  if (cfg.wheel) {
    Vector2 w = GetMouseWheelMoveV();
    if (cfg.horizontal) {
      float dx = w.x;
      if (!cfg.vertical)
        dx += w.y;
      s->offset.x += dx * speed;
    }
    if (cfg.vertical) {
      s->offset.y += w.y * speed;
    }
  }

  if (cfg.drag) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hovered) {
      s->dragging = true;
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
      s->dragging = false;
    }
    if (s->dragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
      Vector2 d = GetMouseDelta();
      if (cfg.horizontal)
        s->offset.x += d.x;
      if (cfg.vertical)
        s->offset.y += d.y;
    }
  }

  if (!cfg.noClamp) {
    Clay_ScrollContainerData sc = Clay_GetScrollContainerData(eid);
    if (sc.found) {
      float maxX =
          sc.contentDimensions.width - sc.scrollContainerDimensions.width;
      float maxY =
          sc.contentDimensions.height - sc.scrollContainerDimensions.height;
      if (maxX < 0)
        maxX = 0;
      if (maxY < 0)
        maxY = 0;
      if (cfg.horizontal) {
        if (s->offset.x > 0)
          s->offset.x = 0;
        if (s->offset.x < -maxX)
          s->offset.x = -maxX;
      }
      if (cfg.vertical) {
        if (s->offset.y > 0)
          s->offset.y = 0;
        if (s->offset.y < -maxY)
          s->offset.y = -maxY;
      }
    }
  }
}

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

/* Headless / no-renderer build.
 *
 * Clay is renderer-agnostic — colors, font ids, layout dimensions, and
 * the rest of the per-frame state still flow into the render-command
 * stream that CC_End() returns, even when nothing draws them. So the
 * setters below mirror the raylib path and store the value into the
 * shared statics; only the genuinely raylib-specific entry points
 * (window flags, GPU fonts, GPU textures) are no-ops. */

void CC_SetWindow(int width, int height, const char *title) {
  (void)width;
  (void)height;
  (void)title;
}
void CC_SetWindowFlags(unsigned int raylib_flags) { (void)raylib_flags; }
void CC_SetBackground(CC_Color color) { cc__background_color = color; }
CC_DrawSlot *CC_AcquireDrawSlot(CC_DrawFn fn, void *user) {
  (void)fn;
  (void)user;
  return NULL;
}
int CC_LoadFont(const char *path, int base_size) {
  (void)path;
  (void)base_size;
  return -1;
}
int CC_SetGlobalFontColor(CC_Color color) {
  cc__font_global_color = color;
  return 0;
}
CC_Color CC_GetGlobalFontColor(void) { return cc__font_global_color; }

int CC_GetGlobalFontId(void) { return cc__font_global_id; }
bool CC_Running(void) { return true; }
bool CC__MousePressedThisFrame(void) { return false; }

void CC__ScrollUpdate(CC_Scroll *s, const char *id, CC_ScrollConfig cfg) {
  (void)s;
  (void)id;
  (void)cfg;
}

static Clay_Dimensions cc__default_measure_text(Clay_StringSlice text,
                                                Clay_TextElementConfig *config,
                                                void *userData) {
  (void)userData;
  float s = (config && config->fontSize > 0) ? (float)config->fontSize : 14.0f;
  return (Clay_Dimensions){(float)text.length * s * 0.5f, s};
}

#endif /* CCOMPOSE_NO_BACKEND */

/* Per-frame pool behind Shadow(). Lives outside the backend #ifdef so
 * headless tests can inspect the emitted CUSTOM commands. */
static CC_ShadowSlot cc__shadow_pool[CC_SHADOW_POOL_SIZE];
static int cc__shadow_pool_used = 0;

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

/* ---------- Shared global font state ---------- */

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

/* ---------- Shared lifecycle ---------- */

void CC_SetViewport(float width, float height) {
  cc__viewport.width = width;
  cc__viewport.height = height;
  if (cc__initialized) {
    Clay_SetLayoutDimensions(cc__viewport);
  }
}

void CC_SetErrorHandler(void (*handler)(CC_ErrorData)) {
  cc__error_handler_override = handler;
}

CC_String CC_StrIntern(const char *s) {
  if (s == NULL || s[0] == '\0') {
    return (CC_String){.isStaticallyAllocated = true, .length = 0, .chars = ""};
  }

  int32_t length = (int32_t)strlen(s);
  const char *interned = cc__intern_get_or_add(s, length);
  return (CC_String){
      .isStaticallyAllocated = true, .length = length, .chars = interned};
}

void CC_Shutdown(void) {
#ifndef CCOMPOSE_NO_BACKEND
  if (cc__initialized) {
    cc__backend_shutdown();
  }
#endif
  cc__intern_shutdown();
  if (cc__arena_memory != NULL) {
    free(cc__arena_memory);
    cc__arena_memory = NULL;
  }
  cc__initialized = false;
}

void CC_Init(void) {
  if (cc__initialized)
    return;

#ifndef CCOMPOSE_NO_BACKEND
  cc__backend_init();
#endif

  uint32_t memory_size = Clay_MinMemorySize();
  cc__arena_memory = malloc(memory_size);
  if (cc__arena_memory == NULL) {
    fprintf(stderr,
            "ccompose: out of memory allocating Clay arena (%u bytes)\n",
            (unsigned)memory_size);
    exit(EXIT_FAILURE);
  }

  Clay_Arena arena =
      Clay_CreateArenaWithCapacityAndMemory(memory_size, cc__arena_memory);
  Clay_Initialize(arena, cc__viewport,
                  (Clay_ErrorHandler){.errorHandlerFunction =
                                          cc__error_handler_override
                                              ? cc__error_handler_override
                                              : cc__default_error_handler});

#ifndef CCOMPOSE_NO_BACKEND
  cc__backend_after_clay_init();
#else
  Clay_SetMeasureTextFunction(cc__default_measure_text, NULL);
#endif

  atexit(CC_Shutdown);
  cc__initialized = true;
}

/* Depth of the open Column/Row/Box/Button scopes, see cc__parents. */
static int cc__depth = 0;

void CC_Begin(void) {
  if (!cc__initialized)
    CC_Init();
#ifndef CCOMPOSE_NO_BACKEND
  cc__image_ref_pool_used = 0;
  cc__backend_begin_frame();
#endif
  cc__depth = 0;
  cc__shadow_pool_used = 0;
  Clay_BeginLayout();
}

CC_RenderCommandArray CC_End(void) {
#ifndef CCOMPOSE_NO_BACKEND
  Clay_RenderCommandArray commands = Clay_EndLayout(GetFrameTime());
  cc__backend_end_frame(commands);
  return commands;
#else
  return Clay_EndLayout(0.0f);
#endif
}

/* ---------- Element scope ---------- */

/* Fallback colour when caller leaves .color zeroed. Alpha != 0 so it's
 * visible, mid-grey matches typical dark-theme dividers., */
static const CC_Color CC_DividerDefaultColor = {0x50, 0x54, 0x5C, 0xFF};

/* Clay has no z-stack layout, so Box builds one. Its first child stays
 * in normal flow and sizes the box. Each later child is wrapped in a
 * floating layer the size of the box that repeats the box's padding and
 * alignment. Layers share zIndex 0, so Clay paints them in declaration
 * order, nested boxes included.
 * vibekit: a Fit() box is sized by its first child only, measure every
 * child if a later one must be able to grow the box. */
#define CC_MAX_DEPTH 64
typedef struct {
  bool box;
  bool has_child;
  Clay_Padding padding;
  Clay_ChildAlignment alignment;
} cc__parent;
static cc__parent cc__parents[CC_MAX_DEPTH];

/* Call before opening a child. Returns true when it opened a layer the
 * caller must close after closing the child. */
static bool cc__layer_begin(void) {
  if (cc__depth == 0 || cc__depth > CC_MAX_DEPTH)
    return false;
  cc__parent *p = &cc__parents[cc__depth - 1];
  if (!p->box)
    return false;
  if (!p->has_child) {
    p->has_child = true;
    return false;
  }
  Clay__OpenElement();
  Clay__ConfigureOpenElement((Clay_ElementDeclaration){
      .layout = {.sizing = {CLAY_SIZING_GROW(0, 0), CLAY_SIZING_GROW(0, 0)},
                 .padding = p->padding,
                 .childAlignment = p->alignment},
      .floating = {.attachTo = CLAY_ATTACH_TO_PARENT,
                   .pointerCaptureMode = CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH,
                   .clipTo = CLAY_CLIP_TO_ATTACHED_PARENT}});
  return true;
}

static void cc__push_parent(bool box, const Clay_ElementDeclaration *decl) {
  if (cc__depth < CC_MAX_DEPTH) {
    cc__parents[cc__depth] =
        (cc__parent){.box = box,
                     .padding = decl->layout.padding,
                     .alignment = decl->layout.childAlignment};
  }
  cc__depth++;
}

static void cc__bare_leaf(CC_LayoutDirection dir, CC_ElementDeclaration decl) {
  decl.layout.layoutDirection = dir;
  Clay__OpenElement();
  Clay__ConfigureOpenElement(decl);
  Clay__CloseElement();
}

static void cc__leaf(CC_LayoutDirection dir, CC_ElementDeclaration decl) {
  bool layered = cc__layer_begin();
  cc__bare_leaf(dir, decl);
  if (layered)
    Clay__CloseElement();
}

void CC__Text(CC_String text, CC_TextElementConfig config) {
  bool layered = cc__layer_begin();
  Clay__OpenTextElement(text, config);
  if (layered)
    Clay__CloseElement();
}

void CC_HSpacer(void) {
  cc__leaf(CC_LEFT_TO_RIGHT,
           (CC_ElementDeclaration){
               .layout = {.sizing = {.width = CLAY_SIZING_GROW(0, 0),
                                     .height = CLAY_SIZING_FIT(0, 0)}}});
}

void CC_VSpacer(void) {
  cc__leaf(CC_TOP_TO_BOTTOM,
           (CC_ElementDeclaration){
               .layout = {.sizing = {.width = CLAY_SIZING_FIT(0, 0),
                                     .height = CLAY_SIZING_GROW(0, 0)}}});
}

void CC_Spacer(CC_SpacerOpts opts) {
  cc__leaf(
      CC_LEFT_TO_RIGHT,
      (CC_ElementDeclaration){
          .layout = {.sizing = {.width = opts.width, .height = opts.height}}});
}

void CC_HDivider(CC_DividerOpts opts) {
  float t = opts.thickness > 0.0f ? opts.thickness : 1.0f;
  CC_Color c = (opts.color.a == 0) ? CC_DividerDefaultColor : opts.color;
  Clay_SizingAxis w = opts.length > 0.0f ? CLAY_SIZING_FIXED(opts.length)
                                         : CLAY_SIZING_GROW(0, 0);
  cc__leaf(
      CC_LEFT_TO_RIGHT,
      (CC_ElementDeclaration){
          .layout = {.sizing = {.width = w, .height = CLAY_SIZING_FIXED(t)}},
          .backgroundColor = c});
}

void CC_VDivider(CC_DividerOpts opts) {
  float t = opts.thickness > 0.0f ? opts.thickness : 1.0f;
  CC_Color c = (opts.color.a == 0) ? CC_DividerDefaultColor : opts.color;
  Clay_SizingAxis h = opts.length > 0.0f ? CLAY_SIZING_FIXED(opts.length)
                                         : CLAY_SIZING_GROW(0, 0);
  cc__leaf(
      CC_TOP_TO_BOTTOM,
      (CC_ElementDeclaration){
          .layout = {.sizing = {.width = CLAY_SIZING_FIXED(t), .height = h}},
          .backgroundColor = c});
}

/* ---------- Progress ---------- */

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

/* A zeroed axis and Fit() are the same value, and a progress leaf has
 * no children to fit, so that value means the caller left it unset. */
static CC_SizingAxis cc__axis_or(CC_SizingAxis axis, CC_SizingAxis fallback) {
  bool unset = axis.type == CLAY__SIZING_TYPE_FIT &&
               axis.size.minMax.min == 0.0f && axis.size.minMax.max == 0.0f;
  return unset ? fallback : axis;
}

void CC_LinearProgress(float value, CC_LinearProgressOpts opts) {
  CC_Color fill = (opts.color.a == 0) ? cc__font_global_color : opts.color;
  CC_Color track = cc__progress_track(fill, opts.trackColor);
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
  DrawRing(center, inner, outer, 0.0f, 360.0f, 64,
           CLAY_COLOR_TO_RAYLIB_COLOR(r->track));
  if (sweep > 0.0f) {
    DrawRing(center, inner, outer, start, start + sweep, 64,
             CLAY_COLOR_TO_RAYLIB_COLOR(r->color));
  }
}
#endif

void CC_CircularProgress(float value, CC_CircularProgressOpts opts) {
  CC_ElementDeclaration decl = {
      .layout = {.sizing = {.width = cc__axis_or(opts.sizing.width,
                                                 CLAY_SIZING_FIXED(40)),
                            .height = cc__axis_or(opts.sizing.height,
                                                  CLAY_SIZING_FIXED(40))}}};
#ifndef CCOMPOSE_NO_BACKEND
  if (cc__ring_pool_used < CC_DRAW_POOL_SIZE) {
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

#ifndef CCOMPOSE_NO_BACKEND
#define GetTimeForCaret() GetTime()
#else
#define GetTimeForCaret() 0.0
#endif

static size_t cc__edit_max(const CC_TextEdit *e) {
  size_t m = e->max_len ? e->max_len : CC_TEXT_EDIT_CAP - 1;
  return m > CC_TEXT_EDIT_CAP - 1 ? CC_TEXT_EDIT_CAP - 1 : m;
}

static bool cc__utf8_cont(unsigned char c) { return (c & 0xC0u) == 0x80u; }

static size_t cc__utf8_prev(const char *s, size_t i) {
  if (i == 0)
    return 0;
  do {
    --i;
  } while (i > 0 && cc__utf8_cont((unsigned char)s[i]));
  return i;
}

static size_t cc__utf8_next(const char *s, size_t len, size_t i) {
  if (i >= len)
    return len;
  do {
    ++i;
  } while (i < len && cc__utf8_cont((unsigned char)s[i]));
  return i;
}

/* Largest prefix of s, at most n bytes, that ends on a code point boundary. */
static size_t cc__utf8_fit(const char *s, size_t n) {
  size_t len = strlen(s);
  if (len <= n)
    return len;
  while (n > 0 && cc__utf8_cont((unsigned char)s[n]))
    --n;
  return n;
}

void CC_TextEditSet(CC_TextEdit *e, const char *s) {
  if (s == NULL)
    s = "";
  size_t n = cc__utf8_fit(s, cc__edit_max(e));
  memcpy(e->text, s, n);
  e->text[n] = '\0';
  e->len = n;
  e->cursor = n;
  e->all_selected = false;
}

static bool cc__edit_clear_selection(CC_TextEdit *e) {
  if (!e->all_selected)
    return false;
  e->all_selected = false;
  if (e->len == 0)
    return false;
  e->text[0] = '\0';
  e->len = e->cursor = 0;
  return true;
}

bool CC_TextEditApply(CC_TextEdit *e, CC_TextEditOp op, const char *text) {
  switch (op) {
  case CC_EDIT_INSERT: {
    bool changed = cc__edit_clear_selection(e);
    if (text == NULL || text[0] == '\0')
      return changed;
    if (e->len >= cc__edit_max(e))
      return changed;
    size_t n = cc__utf8_fit(text, cc__edit_max(e) - e->len);
    if (n == 0)
      return changed;
    memmove(e->text + e->cursor + n, e->text + e->cursor,
            e->len - e->cursor + 1);
    memcpy(e->text + e->cursor, text, n);
    e->len += n;
    e->cursor += n;
    return true;
  }
  case CC_EDIT_BACKSPACE: {
    if (cc__edit_clear_selection(e))
      return true;
    if (e->cursor == 0)
      return false;
    size_t from = cc__utf8_prev(e->text, e->cursor);
    memmove(e->text + from, e->text + e->cursor, e->len - e->cursor + 1);
    e->len -= e->cursor - from;
    e->cursor = from;
    return true;
  }
  case CC_EDIT_DELETE: {
    if (cc__edit_clear_selection(e))
      return true;
    if (e->cursor >= e->len)
      return false;
    size_t to = cc__utf8_next(e->text, e->len, e->cursor);
    memmove(e->text + e->cursor, e->text + to, e->len - to + 1);
    e->len -= to - e->cursor;
    return true;
  }
  case CC_EDIT_LEFT:
    e->all_selected = false;
    e->cursor = cc__utf8_prev(e->text, e->cursor);
    return false;
  case CC_EDIT_RIGHT:
    e->all_selected = false;
    e->cursor = cc__utf8_next(e->text, e->len, e->cursor);
    return false;
  case CC_EDIT_HOME:
    e->all_selected = false;
    e->cursor = 0;
    return false;
  case CC_EDIT_END:
    e->all_selected = false;
    e->cursor = e->len;
    return false;
  case CC_EDIT_SELECT_ALL:
    e->all_selected = e->len > 0;
    e->cursor = e->len;
    return false;
  }
  return false;
}

/* The one focused field, as an interned id. CC_StrIntern returns the same
 * chars for equal content, so pointer equality is id equality. */
static const char *cc__focus_id = NULL;

bool CC_TextInputFocused(const char *id) {
  return cc__focus_id != NULL && cc__focus_id == CC_StrIntern(id).chars;
}

/* Set by CC_TextInputFocus, cleared by the field's next read, which reports
 * FOCUSED once. */
static const char *cc__focus_pending = NULL;

void CC_TextInputBlur(void) {
  cc__focus_id = NULL;
  cc__focus_pending = NULL;
}

void CC_TextInputFocus(const char *id) {
  cc__focus_id = cc__focus_pending = CC_StrIntern(id).chars;
}

#ifndef CCOMPOSE_NO_BACKEND
static int cc__text_input_read(const char *key, bool hovered,
                               CC_TextEdit *edit) {
  int events = 0;
  if (cc__focus_pending == key) {
    cc__focus_pending = NULL;
    events |= CC_TEXT_INPUT_FOCUSED;
  }
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    if (hovered && cc__focus_id != key) {
      cc__focus_id = key;
      events |= CC_TEXT_INPUT_FOCUSED;
    } else if (!hovered && cc__focus_id == key) {
      cc__focus_id = NULL;
      events |= CC_TEXT_INPUT_BLURRED;
    }
  }
  if (cc__focus_id != key)
    return events;

  bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
  int cp;
  while ((cp = GetCharPressed()) > 0) {
    int n = 0;
    const char *utf8 = CodepointToUTF8(cp, &n);
    char buf[5] = {0};
    memcpy(buf, utf8, (size_t)n);
    if (CC_TextEditApply(edit, CC_EDIT_INSERT, buf))
      events |= CC_TEXT_INPUT_CHANGED;
  }
#define CC__KEY(k) (IsKeyPressed(k) || IsKeyPressedRepeat(k))
  if (CC__KEY(KEY_BACKSPACE) && CC_TextEditApply(edit, CC_EDIT_BACKSPACE, NULL))
    events |= CC_TEXT_INPUT_CHANGED;
  if (CC__KEY(KEY_DELETE) && CC_TextEditApply(edit, CC_EDIT_DELETE, NULL))
    events |= CC_TEXT_INPUT_CHANGED;
  if (CC__KEY(KEY_LEFT))
    CC_TextEditApply(edit, CC_EDIT_LEFT, NULL);
  if (CC__KEY(KEY_RIGHT))
    CC_TextEditApply(edit, CC_EDIT_RIGHT, NULL);
#undef CC__KEY
  if (IsKeyPressed(KEY_HOME))
    CC_TextEditApply(edit, CC_EDIT_HOME, NULL);
  if (IsKeyPressed(KEY_END))
    CC_TextEditApply(edit, CC_EDIT_END, NULL);
  if (ctrl && IsKeyPressed(KEY_A))
    CC_TextEditApply(edit, CC_EDIT_SELECT_ALL, NULL);
  if (ctrl && IsKeyPressed(KEY_V)) {
    const char *clip = GetClipboardText();
    if (clip) {
      char line[CC_TEXT_EDIT_CAP];
      size_t n = strcspn(clip, "\r\n");
      if (n > sizeof line - 1)
        n = sizeof line - 1;
      memcpy(line, clip, n);
      line[n] = '\0';
      if (CC_TextEditApply(edit, CC_EDIT_INSERT, line))
        events |= CC_TEXT_INPUT_CHANGED;
    }
  }
  if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
    events |= CC_TEXT_INPUT_SUBMITTED | CC_TEXT_INPUT_BLURRED;
    cc__focus_id = NULL;
  } else if (IsKeyPressed(KEY_ESCAPE)) {
    events |= CC_TEXT_INPUT_BLURRED;
    cc__focus_id = NULL;
  }
  return events;
}
#endif

/* Emit text[from, to) as a Text element, through the interned copy Clay
 * needs to keep for the frame. */
static void cc__text_span(const char *text, size_t from, size_t to,
                          CC_TextElementConfig cfg) {
  if (to <= from)
    return;
  char buf[CC_TEXT_EDIT_CAP];
  memcpy(buf, text + from, to - from);
  buf[to - from] = '\0';
  CC__Text(CC_StrIntern(buf), cfg);
}

int CC_TextInput(const char *id, CC_TextEdit *edit, CC_TextInputOpts opts) {
  int events = 0;
  CC_String name = CC_StrIntern(id);
#ifndef CCOMPOSE_NO_BACKEND
  events = cc__text_input_read(name.chars, CC_PointerOver(CC_SID(name)), edit);
#endif
  bool focused = cc__focus_id == name.chars;

  CC_Color text_color =
      opts.textColor.a == 0 ? cc__font_global_color : opts.textColor;
  CC_Color placeholder = opts.placeholderColor;
  if (placeholder.a == 0) {
    placeholder = text_color;
    placeholder.a *= 0.45f;
  }
  CC_Color caret = opts.caretColor.a == 0 ? text_color : opts.caretColor;
  CC_Color border =
      (focused && opts.borderFocused.a != 0) ? opts.borderFocused : opts.border;
  uint16_t font_size =
      opts.fontSize ? opts.fontSize : (uint16_t)CC_GetGlobalFontSize();
  CC_TextElementConfig cfg = {
      .fontId =
          opts.fontId
              ? opts.fontId
              : (uint16_t)(cc__font_global_id > 0 ? cc__font_global_id : 0),
      .fontSize = font_size,
      .textColor = text_color};

  CC_ElementDeclaration decl = {
      .layout = {.sizing = {.width = cc__axis_or(opts.sizing.width, Grow()),
                            .height =
                                cc__axis_or(opts.sizing.height, Fixed(40))},
                 .padding = (opts.padding.left | opts.padding.right |
                             opts.padding.top | opts.padding.bottom)
                                ? opts.padding
                                : PadSymmetric(12, 10),
                 .childAlignment = {.y = AlignYCenter()}},
      .backgroundColor = opts.background,
      .cornerRadius = RadiusAll(opts.cornerRadius),
      .border = {.color = border, .width = BorderAll(border.a ? 1 : 0)}};

  CC_Scope field = CC_OpenElement(name, CC_LEFT_TO_RIGHT, decl);
  size_t len = edit->len;
  if (edit->all_selected && len > 0) {
    CC_ElementDeclaration sel = {.layout = {.sizing = {Fit(), Fit()}},
                                 .backgroundColor = opts.selectionColor};
    CC_Scope sel_scope = CC_OpenElement((CC_String){0}, CC_LEFT_TO_RIGHT, sel);
    cc__text_span(edit->text, 0, len, cfg);
    CC_CloseScope(&sel_scope);
  } else {
    /* The caret is always laid out so focus never shifts the text, and is
     * painted only while focused and in the lit half of the blink. */
    bool lit = focused && fmod(GetTimeForCaret(), 1.0) < 0.5;
    CC_Color paint = caret;
    if (!lit)
      paint.a = 0;
    cc__text_span(edit->text, 0, edit->cursor, cfg);
    cc__leaf(CC_LEFT_TO_RIGHT,
             (CC_ElementDeclaration){
                 .layout = {.sizing = {Fixed(2), Fixed(font_size)}},
                 .backgroundColor = paint});
    cc__text_span(edit->text, edit->cursor, len, cfg);
    if (len == 0 && opts.placeholder && opts.placeholder[0]) {
      CC_TextElementConfig ph = cfg;
      ph.textColor = placeholder;
      CC__Text(CC_StrIntern(opts.placeholder), ph);
    }
  }
  CC_CloseScope(&field);
  return events;
}

static void cc__open_element_with_id(CC_String id) {
  if (id.length == 0) {
    /* Anonymous element — Clay generates an internal ID. */
    Clay__OpenElement();
  } else {
    Clay__OpenElementWithId(Clay__HashString(id, 0));
  }
}

/* A child that sets its own .floating is already out of flow, so it
 * gets no layer. active == 2 tells CC_CloseScope to close the layer. */
static CC_Scope cc__open_scope(CC_String id, bool box,
                               Clay_ElementDeclaration decl) {
  bool layered =
      decl.floating.attachTo == CLAY_ATTACH_TO_NONE && cc__layer_begin();
  cc__open_element_with_id(id);
  Clay__ConfigureOpenElement(decl);
  cc__push_parent(box, &decl);
  return (CC_Scope){.active = layered ? 2 : 1};
}

CC_Scope CC_OpenElement(CC_String id, Clay_LayoutDirection direction,
                        Clay_ElementDeclaration decl) {
  decl.layout.layoutDirection = direction;
  return cc__open_scope(id, false, decl);
}

CC_Scope CC_OpenBox(CC_String id, Clay_ElementDeclaration decl) {
  decl.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
  return cc__open_scope(id, true, decl);
}

CC_Scope CC_OpenButton(CC_String id, Clay_ElementDeclaration decl) {
  decl.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
  bool layered =
      decl.floating.attachTo == CLAY_ATTACH_TO_NONE && cc__layer_begin();
  cc__open_element_with_id(id);
  /* vibekit: a press that started outside the button also counts, track
   * the press origin id if that ever matters. */
  if (Clay_Hovered()) {
    Clay_PointerData pointer = Clay_GetPointerState();
    bool down = pointer.state == CLAY_POINTER_DATA_PRESSED ||
                pointer.state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME;
    decl.backgroundColor.a *=
        down ? CC_BUTTON_PRESS_ALPHA : CC_BUTTON_HOVER_ALPHA;
  }
  Clay__ConfigureOpenElement(decl);
  cc__push_parent(false, &decl);
  return (CC_Scope){.active = layered ? 2 : 1};
}

void CC_CloseScope(CC_Scope *scope) {
  if (!scope->active)
    return;
  Clay__CloseElement();
  if (cc__depth > 0)
    cc__depth--;
  if (scope->active == 2)
    Clay__CloseElement();
  scope->active = 0;
}

/* ========================================================================
 * Easing functions
 * ========================================================================
 *
 * Each function follows Clay_EaseOut's contract:
 *   - Compute a curve value from elapsedTime / duration
 *   - Lerp every flagged property from initial -> target by that curve
 *   - Return true when the animation is complete (ratio >= 1)
 *
 * The interpolation body is identical across all easings — only the
 * curve differs. CC__APPLY_LERP_ factors out the repetitive part.
 */

/* (t) must be a plain variable or constant — it is evaluated once per
 * active property (up to 16 times). */
#define CC__APPLY_LERP_(args, t)                                               \
  do {                                                                         \
    if ((args).properties & CLAY_TRANSITION_PROPERTY_X)                        \
      (args).current->boundingBox.x = CLAY__LERP(                              \
          (args).initial.boundingBox.x, (args).target.boundingBox.x, (t));     \
    if ((args).properties & CLAY_TRANSITION_PROPERTY_Y)                        \
      (args).current->boundingBox.y = CLAY__LERP(                              \
          (args).initial.boundingBox.y, (args).target.boundingBox.y, (t));     \
    if ((args).properties & CLAY_TRANSITION_PROPERTY_WIDTH)                    \
      (args).current->boundingBox.width =                                      \
          CLAY__LERP((args).initial.boundingBox.width,                         \
                     (args).target.boundingBox.width, (t));                    \
    if ((args).properties & CLAY_TRANSITION_PROPERTY_HEIGHT)                   \
      (args).current->boundingBox.height =                                     \
          CLAY__LERP((args).initial.boundingBox.height,                        \
                     (args).target.boundingBox.height, (t));                   \
    if ((args).properties & CLAY_TRANSITION_PROPERTY_BACKGROUND_COLOR) {       \
      (args).current->backgroundColor = (Clay_Color){                          \
          .r = CLAY__LERP((args).initial.backgroundColor.r,                    \
                          (args).target.backgroundColor.r, (t)),               \
          .g = CLAY__LERP((args).initial.backgroundColor.g,                    \
                          (args).target.backgroundColor.g, (t)),               \
          .b = CLAY__LERP((args).initial.backgroundColor.b,                    \
                          (args).target.backgroundColor.b, (t)),               \
          .a = CLAY__LERP((args).initial.backgroundColor.a,                    \
                          (args).target.backgroundColor.a, (t)),               \
      };                                                                       \
    }                                                                          \
    if ((args).properties & CLAY_TRANSITION_PROPERTY_OVERLAY_COLOR) {          \
      (args).current->overlayColor = (Clay_Color){                             \
          .r = CLAY__LERP((args).initial.overlayColor.r,                       \
                          (args).target.overlayColor.r, (t)),                  \
          .g = CLAY__LERP((args).initial.overlayColor.g,                       \
                          (args).target.overlayColor.g, (t)),                  \
          .b = CLAY__LERP((args).initial.overlayColor.b,                       \
                          (args).target.overlayColor.b, (t)),                  \
          .a = CLAY__LERP((args).initial.overlayColor.a,                       \
                          (args).target.overlayColor.a, (t)),                  \
      };                                                                       \
    }                                                                          \
    if ((args).properties & CLAY_TRANSITION_PROPERTY_BORDER_COLOR) {           \
      (args).current->borderColor = (Clay_Color){                              \
          .r = CLAY__LERP((args).initial.borderColor.r,                        \
                          (args).target.borderColor.r, (t)),                   \
          .g = CLAY__LERP((args).initial.borderColor.g,                        \
                          (args).target.borderColor.g, (t)),                   \
          .b = CLAY__LERP((args).initial.borderColor.b,                        \
                          (args).target.borderColor.b, (t)),                   \
          .a = CLAY__LERP((args).initial.borderColor.a,                        \
                          (args).target.borderColor.a, (t)),                   \
      };                                                                       \
    }                                                                          \
    if ((args).properties & CLAY_TRANSITION_PROPERTY_BORDER_WIDTH) {           \
      (args).current->borderWidth = (Clay_BorderWidth){                        \
          .left = (uint16_t)CLAY__LERP((args).initial.borderWidth.left,        \
                                       (args).target.borderWidth.left, (t)),   \
          .right = (uint16_t)CLAY__LERP((args).initial.borderWidth.right,      \
                                        (args).target.borderWidth.right, (t)), \
          .top = (uint16_t)CLAY__LERP((args).initial.borderWidth.top,          \
                                      (args).target.borderWidth.top, (t)),     \
          .bottom =                                                            \
              (uint16_t)CLAY__LERP((args).initial.borderWidth.bottom,          \
                                   (args).target.borderWidth.bottom, (t)),     \
          .betweenChildren = (uint16_t)CLAY__LERP(                             \
              (args).initial.borderWidth.betweenChildren,                      \
              (args).target.borderWidth.betweenChildren, (t)),                 \
      };                                                                       \
    }                                                                          \
    /* CLAY_TRANSITION_PROPERTY_CORNER_RADIUS (64): Clay_TransitionData        \
     * has no cornerRadius field; not interpolable in current Clay API         \
     * and intentionally unhandled (same as Clay_EaseOut). */                  \
  } while (0)

bool CC_Linear(CC_TransitionArgs arguments) {
  float ratio = 1.0f;
  if (arguments.duration > 0)
    ratio = CLAY__MIN(arguments.elapsedTime / arguments.duration, 1.0f);
  CC__APPLY_LERP_(arguments, ratio);
  return ratio >= 1.0f;
}

bool CC_EaseIn(CC_TransitionArgs arguments) {
  float ratio = 1.0f;
  if (arguments.duration > 0)
    ratio = CLAY__MIN(arguments.elapsedTime / arguments.duration, 1.0f);
  float curve = ratio * ratio * ratio; /* cubic ease-in */
  CC__APPLY_LERP_(arguments, curve);
  return ratio >= 1.0f;
}

bool CC_EaseInOut(CC_TransitionArgs arguments) {
  float ratio = 1.0f;
  if (arguments.duration > 0)
    ratio = CLAY__MIN(arguments.elapsedTime / arguments.duration, 1.0f);
  float curve = ratio < 0.5f
                    ? 4.0f * ratio * ratio * ratio
                    : 1.0f - (-2.0f * ratio + 2.0f) * (-2.0f * ratio + 2.0f) *
                                 (-2.0f * ratio + 2.0f) / 2.0f;
  CC__APPLY_LERP_(arguments, curve);
  return ratio >= 1.0f;
}
