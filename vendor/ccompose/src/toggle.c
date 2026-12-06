/* toggle.c: Toggle and Segmented. */

#include "internal.h"

static const CC_Color cc__white = {255, 255, 255, 255};

/* True on the frame the pointer goes down over the element named id. */
static bool cc__pressed(CC_String id) {
  return CC_PointerOver(CC_SID(id)) &&
         Clay_GetPointerState().state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME;
}

bool CC_Toggle(const char *id, bool *on, CC_ToggleOpts opts) {
  CC_String name = CC_StrIntern(id);
  bool pressed = on != NULL && cc__pressed(name);
  if (pressed)
    *on = !*on;
  bool is_on = on != NULL && *on;

  float width = opts.width > 0.0f ? opts.width : 44.0f;
  float height = opts.height > 0.0f ? opts.height : 24.0f;
  float inset = opts.knobInset > 0.0f ? opts.knobInset : 3.0f;
  float knob = height - 2.0f * inset;
  if (knob < 0.0f)
    knob = 0.0f;
  CC_Color on_color =
      opts.onColor.a == 0 ? cc__font_global_color : opts.onColor;
  CC_Color off_color = opts.offColor;
  if (off_color.a == 0) {
    off_color = on_color;
    off_color.a *= 0.25f;
  }
  CC_Color knob_color = opts.knobColor.a == 0 ? cc__white : opts.knobColor;

  CC_ElementDeclaration track = {
      .layout = {.sizing = {Fixed(width), Fixed(height)},
                 .padding = PadAll((uint16_t)inset),
                 .childAlignment = {.x = is_on ? AlignXEnd() : AlignXStart(),
                                    .y = AlignYCenter()}},
      .backgroundColor = is_on ? on_color : off_color,
      .cornerRadius = RadiusAll(999)};
  CC_Scope scope = CC_OpenElement(name, CC_LEFT_TO_RIGHT, track);
  cc__leaf(
      CC_LEFT_TO_RIGHT,
      (CC_ElementDeclaration){.layout = {.sizing = {Fixed(knob), Fixed(knob)}},
                              .backgroundColor = knob_color,
                              .cornerRadius = RadiusAll(999)});
  CC_CloseScope(&scope);
  return pressed;
}

bool CC_Segmented(const char *id, const char *const *labels, int count,
                  int *selected, CC_SegmentedOpts opts) {
  if (labels == NULL || count <= 0)
    return false;
  CC_String name = CC_StrIntern(id);

  bool pressed = false;
  for (int i = 0; i < count; ++i) {
    if (cc__pressed(CC_StrIntern(CC_IdI(id, i)))) {
      pressed = true;
      if (selected != NULL)
        *selected = i;
    }
  }
  int current = selected != NULL ? *selected : -1;

  float radius = opts.cornerRadius > 0.0f ? opts.cornerRadius : 6.0f;
  uint16_t padding = opts.padding ? opts.padding : 12;
  CC_Color sel_color =
      opts.selectedColor.a == 0 ? cc__font_global_color : opts.selectedColor;
  CC_Color text_color =
      opts.textColor.a == 0 ? cc__font_global_color : opts.textColor;
  CC_Color sel_text =
      opts.selectedTextColor.a == 0 ? cc__white : opts.selectedTextColor;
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
  CC_Scope row = CC_OpenElement(name, CC_LEFT_TO_RIGHT, track);
  for (int i = 0; i < count; ++i) {
    bool on = i == current;
    CC_ElementDeclaration seg = {
        .layout = {.sizing = {Grow(), Grow()},
                   .padding = {padding, padding, 0, 0},
                   .childAlignment = {.x = AlignXCenter(),
                                      .y = AlignYCenter()}},
        .backgroundColor = on ? sel_color : (CC_Color){0},
        .cornerRadius = RadiusAll(radius)};
    CC_Scope cell =
        CC_OpenElement(CC_StrIntern(CC_IdI(id, i)), CC_LEFT_TO_RIGHT, seg);
    cfg.textColor = on ? sel_text : text_color;
    CC__Text(CC_StrIntern(labels[i] ? labels[i] : ""), cfg);
    CC_CloseScope(&cell);
  }
  CC_CloseScope(&row);
  return pressed;
}
