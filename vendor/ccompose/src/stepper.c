/* stepper.c: Stepper. */

#include <limits.h>
#include <stdio.h>

#include "internal.h"

/* True on the frame the pointer goes down over the element named id. */
static bool cc__pressed(CC_String id) {
  return CC_PointerOver(CC_SID(id)) &&
         Clay_GetPointerState().state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME;
}

/* vibekit: the value text lives in this ring until the slot comes round
 * again, so at most 128 steppers can be drawn per frame before a text
 * still waiting to render is overwritten. Grow the ring if that bites. */
static char cc__stepper_text[128][16];
static int cc__stepper_next = 0;

static CC_String cc__stepper_format(int value) {
  char *buf = cc__stepper_text[cc__stepper_next];
  cc__stepper_next = (cc__stepper_next + 1) % 128;
  int length = snprintf(buf, sizeof cc__stepper_text[0], "%d", value);
  if (length < 0)
    length = 0;
  return (CC_String){
      .isStaticallyAllocated = false, .length = length, .chars = buf};
}

static int cc__stepper_apply(int value, long long delta, CC_StepperOpts opts) {
  long long next = (long long)value + delta;
  if (opts.min != 0 || opts.max != 0) {
    if (next < opts.min)
      next = opts.min;
    if (next > opts.max)
      next = opts.max;
  }
  if (next < INT_MIN)
    next = INT_MIN;
  if (next > INT_MAX)
    next = INT_MAX;
  return (int)next;
}

bool CC_Stepper(const char *id, int *value, CC_StepperOpts opts) {
  CC_String name = CC_StrIntern(id);
  CC_String dec_id = CC_StrIntern(CC_IdF("%s.dec", id));
  CC_String inc_id = CC_StrIntern(CC_IdF("%s.inc", id));

  long long step = opts.step != 0 ? opts.step : 1;
  bool changed = false;
  if (value != NULL) {
    long long delta = 0;
    if (cc__pressed(dec_id))
      delta = -step;
    else if (cc__pressed(inc_id))
      delta = step;
    if (delta != 0) {
      int next = cc__stepper_apply(*value, delta, opts);
      changed = next != *value;
      *value = next;
    }
  }
  int shown = value != NULL ? *value : 0;

  float button_width = opts.buttonWidth > 0.0f ? opts.buttonWidth : 32.0f;
  float radius = opts.cornerRadius > 0.0f ? opts.cornerRadius : 6.0f;
  uint16_t padding = opts.padding ? opts.padding : 12;
  CC_Color text_color =
      opts.textColor.a == 0 ? cc__font_global_color : opts.textColor;
  CC_Color button_text =
      opts.buttonTextColor.a == 0 ? text_color : opts.buttonTextColor;
  CC_TextElementConfig cfg = {
      .fontId = opts.fontId ? opts.fontId : (uint16_t)CC_GetGlobalFontId(),
      .fontSize =
          opts.fontSize ? opts.fontSize : (uint16_t)CC_GetGlobalFontSize()};

  CC_ElementDeclaration track = {
      .layout = {.sizing = {.width = opts.sizing.width,
                            .height =
                                cc__axis_or(opts.sizing.height, Fixed(32))}},
      .backgroundColor = opts.color,
      .cornerRadius = RadiusAll(radius)};
  CC_ElementDeclaration button = {
      .layout = {.sizing = {Fixed(button_width), Grow()},
                 .childAlignment = {.x = AlignXCenter(), .y = AlignYCenter()}},
      .backgroundColor = opts.buttonColor,
      .cornerRadius = RadiusAll(radius)};
  CC_ElementDeclaration cell = {
      .layout = {.sizing = {Fit(), Grow()},
                 .padding = {padding, padding, 0, 0},
                 .childAlignment = {.x = AlignXCenter(), .y = AlignYCenter()}}};

  CC_Scope row = CC_OpenElement(name, CC_LEFT_TO_RIGHT, track);

  CC_Scope dec = CC_OpenButton(dec_id, button);
  cfg.textColor = button_text;
  CC__Text(CC_StrIntern("-"), cfg);
  CC_CloseScope(&dec);

  CC_Scope mid = CC_OpenElement(CC_StrIntern(""), CC_LEFT_TO_RIGHT, cell);
  cfg.textColor = text_color;
  CC__Text(cc__stepper_format(shown), cfg);
  CC_CloseScope(&mid);

  CC_Scope inc = CC_OpenButton(inc_id, button);
  cfg.textColor = button_text;
  CC__Text(CC_StrIntern("+"), cfg);
  CC_CloseScope(&inc);

  CC_CloseScope(&row);
  return changed;
}
