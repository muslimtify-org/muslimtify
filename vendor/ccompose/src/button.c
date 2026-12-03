/* button.c: Button scope and pointer press state. */

#include "internal.h"

#ifndef CCOMPOSE_NO_BACKEND
bool CC__MousePressedThisFrame(void) {
  return IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
#else
bool CC__MousePressedThisFrame(void) { return false; }
#endif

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
