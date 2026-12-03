/* core.c: lifecycle, window settings and frame begin/end. */

#include "internal.h"

#include <stdio.h>
#include <stdlib.h>

bool cc__initialized = false;
Clay_Dimensions cc__viewport = {800.0f, 600.0f};

/* Meaningful with or without a renderer: Clay carries it into the render
 * command stream either way, so headless builds store it too. */
CC_Color cc__background_color = {0, 0, 0, 255};

static void *cc__arena_memory = NULL;
static void (*cc__error_handler_override)(CC_ErrorData) = NULL;

static void cc__default_error_handler(CC_ErrorData error) {
  fprintf(stderr, "ccompose/clay error: %.*s\n", (int)error.errorText.length,
          error.errorText.chars);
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

void CC_Shutdown(void) {
#ifndef CCOMPOSE_NO_BACKEND
  if (cc__initialized) {
    cc__backend_shutdown();
  }
#endif
  cc__task_shutdown();
  cc__intern_shutdown();
  if (cc__arena_memory != NULL) {
    free(cc__arena_memory);
    cc__arena_memory = NULL;
    /* Clay's context lived in that arena. Clear it so the next CC_Init
     * does not read the freed memory in Clay_MinMemorySize. */
    Clay_SetCurrentContext(NULL);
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
  cc__headless_after_clay_init();
#endif

  atexit(CC_Shutdown);
  cc__initialized = true;
}

void CC_Begin(void) {
  if (!cc__initialized)
    CC_Init();
#ifndef CCOMPOSE_NO_BACKEND
  cc__image_reset();
  cc__draw_reset();
  cc__progress_reset();
  cc__backend_begin_frame();
#endif
  cc__element_reset();
  cc__shadow_reset();
  cc__task_poll();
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
