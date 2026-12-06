/* core.c: lifecycle, window settings and frame begin/end. */

#include "internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

bool cc__initialized = false;
Clay_Dimensions cc__viewport = {800.0f, 600.0f};

/* Meaningful with or without a renderer: Clay carries it into the render
 * command stream either way, so headless builds store it too. */
CC_Color cc__background_color = {0, 0, 0, 255};

bool cc__redraw_wanted = false;
static double cc__frames_until = 0.0;
static bool cc__frame_requested = false;

static void *cc__arena_memory = NULL;
static void (*cc__error_handler_override)(CC_ErrorData) = NULL;

static void cc__default_error_handler(CC_ErrorData error) {
  fprintf(stderr, "ccompose/clay error: %.*s\n", (int)error.errorText.length,
          error.errorText.chars);
}

#ifdef CCOMPOSE_NO_BACKEND
/* Headless clock. timespec_get is the one C11 clock call that Linux,
 * macOS and MSVC all have. It reads wall time, so CC_Time clamps it to
 * never run backwards. */
static double cc__start_time = 0.0;
static double cc__last_time = 0.0;
static double cc__last_begin = -1.0;
static float cc__frame_time = 0.0f;

static double cc__now(void) {
  struct timespec ts;
  if (timespec_get(&ts, TIME_UTC) != TIME_UTC)
    return 0.0;
  return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}
#endif

double CC_Time(void) {
  if (!cc__initialized)
    return 0.0;
#ifndef CCOMPOSE_NO_BACKEND
  return GetTime();
#else
  double t = cc__now() - cc__start_time;
  if (t > cc__last_time)
    cc__last_time = t;
  return cc__last_time;
#endif
}

float CC_FrameTime(void) {
  if (!cc__initialized)
    return 0.0f;
#ifndef CCOMPOSE_NO_BACKEND
  return GetFrameTime();
#else
  return cc__frame_time;
#endif
}

#ifndef CCOMPOSE_NO_BACKEND

int cc__window_width = 800;
int cc__window_height = 600;
const char *cc__window_title = "ccompose";
unsigned int cc__window_flags =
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

bool CC_Running(void) { return !WindowShouldClose(); }

#else /* CCOMPOSE_NO_BACKEND */

/* No window in headless builds, so the window setters are no-ops. */
void CC_SetWindow(int width, int height, const char *title) {
  (void)width;
  (void)height;
  (void)title;
}
void CC_SetWindowFlags(unsigned int raylib_flags) { (void)raylib_flags; }
bool CC_Running(void) { return true; }

#endif /* CCOMPOSE_NO_BACKEND */

void CC_SetBackground(CC_Color color) { cc__background_color = color; }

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

void CC_RequestFrames(double seconds) {
  cc__frame_requested = true;
  if (seconds > 0.0) {
    double until = CC_Time() + seconds;
    if (until > cc__frames_until)
      cc__frames_until = until;
  }
}

void CC_Shutdown(void) {
#ifndef CCOMPOSE_NO_BACKEND
  if (cc__initialized) {
    cc__backend_shutdown();
  }
#endif
  cc__task_shutdown();
  cc__popup_reset();
  cc__intern_shutdown();
  cc__toast_shutdown();
  if (cc__arena_memory != NULL) {
    free(cc__arena_memory);
    cc__arena_memory = NULL;
    /* Clay's context lived in that arena. Clear it so the next CC_Init
     * does not read the freed memory in Clay_MinMemorySize. */
    Clay_SetCurrentContext(NULL);
  }
  cc__initialized = false;
  cc__frames_until = 0.0;
  cc__frame_requested = false;
  cc__redraw_wanted = false;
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
  cc__headless_after_clay_init();
  cc__start_time = cc__now();
  cc__last_time = 0.0;
  cc__last_begin = -1.0;
  cc__frame_time = 0.0f;
#endif

  atexit(CC_Shutdown);
  cc__initialized = true;
  CC_RequestFrames(0.1);
}

void CC_Begin(void) {
  if (!cc__initialized)
    CC_Init();
#ifdef CCOMPOSE_NO_BACKEND
  double now = CC_Time();
  if (cc__last_begin >= 0.0)
    cc__frame_time = (float)(now - cc__last_begin);
  cc__last_begin = now;
#endif
#ifndef CCOMPOSE_NO_BACKEND
  cc__image_reset();
  cc__draw_reset();
  cc__progress_reset();
  cc__backend_begin_frame();
#endif
  cc__element_reset();
  cc__shadow_reset();
  if (cc__task_poll())
    CC_RequestFrames(0);
  Clay_BeginLayout();
}

CC_RenderCommandArray CC_End(void) {
#ifndef CCOMPOSE_NO_BACKEND
  Clay_RenderCommandArray commands = Clay_EndLayout(GetFrameTime());
#else
  Clay_RenderCommandArray commands = Clay_EndLayout(0.0f);
#endif
  cc__redraw_wanted = cc__frame_requested || CC_Time() < cc__frames_until ||
                      cc__clay_animating();
  cc__frame_requested = false;
#ifndef CCOMPOSE_NO_BACKEND
  cc__backend_end_frame(commands, cc__redraw_wanted);
#endif
  return commands;
}

bool CC_Screenshot(const char *path) {
#ifndef CCOMPOSE_NO_BACKEND
  if (path == NULL || !cc__initialized)
    return false;
  /* vibekit: reads the back buffer after EndDrawing swapped it, as
   * raylib's own F12 screenshot does. GL leaves it undefined, so a driver
   * that discards it gives a blank image. Upgrade path: capture inside
   * cc__backend_end_frame before EndDrawing. */
  Image img = LoadImageFromScreen();
  bool ok = ExportImage(img, path);
  UnloadImage(img);
  return ok;
#else
  (void)path;
  return false;
#endif
}
