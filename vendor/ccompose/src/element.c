/* element.c: element scopes (Column, Row, Box, Element), Box layers and
 * the Text leaf. */

#include "internal.h"

/* Depth of the open Column/Row/Box/Button scopes, see cc__parents. */
static int cc__depth = 0;

void cc__element_reset(void) { cc__depth = 0; }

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
bool cc__layer_begin(void) {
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

void cc__push_parent(bool box, const Clay_ElementDeclaration *decl) {
  if (cc__depth < CC_MAX_DEPTH) {
    cc__parents[cc__depth] =
        (cc__parent){.box = box,
                     .padding = decl->layout.padding,
                     .alignment = decl->layout.childAlignment};
  }
  cc__depth++;
}

void cc__bare_leaf(CC_LayoutDirection dir, CC_ElementDeclaration decl) {
  decl.layout.layoutDirection = dir;
  Clay__OpenElement();
  Clay__ConfigureOpenElement(decl);
  Clay__CloseElement();
}

void cc__leaf(CC_LayoutDirection dir, CC_ElementDeclaration decl) {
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

/* A zeroed axis and Fit() are the same value, and a progress leaf has
 * no children to fit, so that value means the caller left it unset. */
CC_SizingAxis cc__axis_or(CC_SizingAxis axis, CC_SizingAxis fallback) {
  bool unset = axis.type == CLAY__SIZING_TYPE_FIT &&
               axis.size.minMax.min == 0.0f && axis.size.minMax.max == 0.0f;
  return unset ? fallback : axis;
}

void cc__open_element_with_id(CC_String id) {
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
