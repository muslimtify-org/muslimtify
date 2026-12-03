/* clay_impl.c: Clay's implementation, the raylib renderer and the backend
 * glue that drives them.
 *
 * Clay is single-header, so exactly one TU defines CLAY_IMPLEMENTATION.
 * The raylib renderer is a .c file whose measure function is static, so
 * the backend hooks that call it live in this TU too. */

#define CLAY_IMPLEMENTATION
#include "internal.h"

#ifndef CCOMPOSE_NO_BACKEND

#include "clay_renderer_raylib.c"

void cc__backend_init(void) {
  Clay_Raylib_Initialize(cc__window_width, cc__window_height, cc__window_title,
                         cc__window_flags);
  SetExitKey(KEY_NULL); /* Escape blurs a text field, it must not quit. */
  cc__fonts[0] = GetFontDefault();
  cc__font_count = 1;
  cc__font_global_id = 0;
  cc__viewport =
      (Clay_Dimensions){(float)GetScreenWidth(), (float)GetScreenHeight()};
}

void cc__backend_after_clay_init(void) {
  Clay_SetMeasureTextFunction(Raylib_MeasureText, cc__fonts);
}

void cc__backend_begin_frame(void) {
  Clay_SetLayoutDimensions(
      (Clay_Dimensions){(float)GetScreenWidth(), (float)GetScreenHeight()});
  Vector2 mouse = GetMousePosition();
  Clay_SetPointerState((Clay_Vector2){mouse.x, mouse.y},
                       IsMouseButtonDown(MOUSE_BUTTON_LEFT));
  Vector2 wheel = GetMouseWheelMoveV();
  Clay_UpdateScrollContainers(true, (Clay_Vector2){wheel.x, wheel.y},
                              GetFrameTime());
}

void cc__backend_end_frame(Clay_RenderCommandArray commands) {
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

void cc__backend_shutdown(void) {
  for (int i = 1; i < cc__font_count; ++i) {
    UnloadFont(cc__fonts[i]);
  }
  cc__font_count = 0;
  cc__font_global_id = 0;
  Clay_Raylib_Close();
}

#else /* CCOMPOSE_NO_BACKEND */

static Clay_Dimensions cc__default_measure_text(Clay_StringSlice text,
                                                Clay_TextElementConfig *config,
                                                void *userData) {
  (void)userData;
  float s = (config && config->fontSize > 0) ? (float)config->fontSize : 14.0f;
  return (Clay_Dimensions){(float)text.length * s * 0.5f, s};
}

void cc__headless_after_clay_init(void) {
  Clay_SetMeasureTextFunction(cc__default_measure_text, NULL);
}

#endif /* CCOMPOSE_NO_BACKEND */
