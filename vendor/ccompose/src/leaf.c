/* leaf.c: Spacer and Divider leaves. */

#include "internal.h"

/* Fallback colour when caller leaves .color zeroed. Alpha != 0 so it's
 * visible, mid-grey matches typical dark-theme dividers., */
static const CC_Color CC_DividerDefaultColor = {0x50, 0x54, 0x5C, 0xFF};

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
