/* clay_impl.c: Clay's implementation, the raylib renderer and the backend
 * glue that drives them.
 *
 * Clay is single-header, so exactly one TU defines CLAY_IMPLEMENTATION.
 * The raylib renderer is a .c file whose measure function is static, so
 * the backend hooks that call it live in this TU too. */

#define CLAY_IMPLEMENTATION
#include "internal.h"
#include <math.h>

Clay_CornerRadius cc__clamp_corners(Clay_CornerRadius r, float width,
                                    float height) {
  float max = (width < height ? width : height) * 0.5f;
  if (!(max > 0))
    max = 0;
  float *c[4] = {&r.topLeft, &r.topRight, &r.bottomLeft, &r.bottomRight};
  for (int i = 0; i < 4; i++)
    *c[i] = *c[i] > max ? max : (*c[i] > 0 ? *c[i] : 0);
  return r;
}

int cc__rounded_rect_fan(float x, float y, float w, float h,
                         Clay_CornerRadius r, int segments, float *xy) {
  float rad[4] = {r.topLeft, r.bottomLeft, r.bottomRight, r.topRight};
  float cx[4] = {x + rad[0], x + rad[1], x + w - rad[2], x + w - rad[3]};
  float cy[4] = {y + rad[0], y + h - rad[1], y + h - rad[2], y + rad[3]};
  int n = 0;
  xy[n++] = x + w * 0.5f;
  xy[n++] = y + h * 0.5f;
  for (int k = 0; k < 4; k++) {
    if (!(rad[k] > 0)) {
      xy[n++] = cx[k];
      xy[n++] = cy[k];
      continue;
    }
    float start = (270.0f - 90.0f * k) * 3.14159265f / 180.0f;
    for (int s = 0; s <= segments; s++) {
      float a = start - 1.57079633f * s / segments;
      xy[n++] = cx[k] + rad[k] * cosf(a);
      xy[n++] = cy[k] + rad[k] * sinf(a);
    }
  }
  xy[n] = xy[2];
  xy[n + 1] = xy[3];
  n += 2;
  return n / 2;
}

bool cc__clay_animating(void) {
  Clay_Context *context = Clay_GetCurrentContext();
  if (context == NULL)
    return false;
  for (int32_t i = 0; i < context->transitionDatas.length; i++) {
    if (Clay__TransitionDataInternalArray_Get(&context->transitionDatas, i)
            ->state != CLAY_TRANSITION_STATE_IDLE)
      return true;
  }
  for (int32_t i = 0; i < context->scrollContainerDatas.length; i++) {
    Clay__ScrollContainerDataInternal *d =
        Clay__ScrollContainerDataInternalArray_Get(
            &context->scrollContainerDatas, i);
    if (d->scrollMomentum.x != 0 || d->scrollMomentum.y != 0 ||
        d->pointerScrollActive)
      return true;
  }
  return false;
}

#ifndef CCOMPOSE_NO_BACKEND

#include "clay_renderer_raylib.c"

void cc__fill_box(Clay_BoundingBox bb, Clay_CornerRadius r, Clay_Color c) {
  cc__fill_rect(bb, r, CC_ToRaylibColor(c));
}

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

void cc__backend_end_frame(Clay_RenderCommandArray commands, bool redraw) {
  if (cc__font_grow(commands)) {
    redraw = true;
    CC_RequestFrames(0);
  }
  BeginDrawing();
  ClearBackground((Color){
      (unsigned char)cc__background_color.r,
      (unsigned char)cc__background_color.g,
      (unsigned char)cc__background_color.b,
      (unsigned char)cc__background_color.a,
  });
  Clay_Raylib_Render(commands, cc__fonts);
  if (redraw)
    DisableEventWaiting();
  else
    EnableEventWaiting();
  EndDrawing();
  if (!redraw)
    CC_RequestFrames(0.1); /* the wait returned on input */
}

void cc__backend_shutdown(void) {
  for (int i = 1; i < cc__font_count; ++i) {
    UnloadFont(cc__fonts[i]);
  }
  cc__font_free_paths();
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
