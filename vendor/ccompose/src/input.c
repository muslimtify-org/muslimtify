/* input.c: keyboard and mouse queries over the backend. */

#include "internal.h"

#ifndef CCOMPOSE_NO_BACKEND

#define CC__SAME(name) _Static_assert((int)CC_##name == (int)name, #name)
CC__SAME(KEY_NULL);
CC__SAME(KEY_APOSTROPHE);
CC__SAME(KEY_COMMA);
CC__SAME(KEY_MINUS);
CC__SAME(KEY_PERIOD);
CC__SAME(KEY_SLASH);
CC__SAME(KEY_ZERO);
CC__SAME(KEY_ONE);
CC__SAME(KEY_TWO);
CC__SAME(KEY_THREE);
CC__SAME(KEY_FOUR);
CC__SAME(KEY_FIVE);
CC__SAME(KEY_SIX);
CC__SAME(KEY_SEVEN);
CC__SAME(KEY_EIGHT);
CC__SAME(KEY_NINE);
CC__SAME(KEY_SEMICOLON);
CC__SAME(KEY_EQUAL);
CC__SAME(KEY_A);
CC__SAME(KEY_B);
CC__SAME(KEY_C);
CC__SAME(KEY_D);
CC__SAME(KEY_E);
CC__SAME(KEY_F);
CC__SAME(KEY_G);
CC__SAME(KEY_H);
CC__SAME(KEY_I);
CC__SAME(KEY_J);
CC__SAME(KEY_K);
CC__SAME(KEY_L);
CC__SAME(KEY_M);
CC__SAME(KEY_N);
CC__SAME(KEY_O);
CC__SAME(KEY_P);
CC__SAME(KEY_Q);
CC__SAME(KEY_R);
CC__SAME(KEY_S);
CC__SAME(KEY_T);
CC__SAME(KEY_U);
CC__SAME(KEY_V);
CC__SAME(KEY_W);
CC__SAME(KEY_X);
CC__SAME(KEY_Y);
CC__SAME(KEY_Z);
CC__SAME(KEY_LEFT_BRACKET);
CC__SAME(KEY_BACKSLASH);
CC__SAME(KEY_RIGHT_BRACKET);
CC__SAME(KEY_GRAVE);
CC__SAME(KEY_SPACE);
CC__SAME(KEY_ESCAPE);
CC__SAME(KEY_ENTER);
CC__SAME(KEY_TAB);
CC__SAME(KEY_BACKSPACE);
CC__SAME(KEY_INSERT);
CC__SAME(KEY_DELETE);
CC__SAME(KEY_RIGHT);
CC__SAME(KEY_LEFT);
CC__SAME(KEY_DOWN);
CC__SAME(KEY_UP);
CC__SAME(KEY_PAGE_UP);
CC__SAME(KEY_PAGE_DOWN);
CC__SAME(KEY_HOME);
CC__SAME(KEY_END);
CC__SAME(KEY_CAPS_LOCK);
CC__SAME(KEY_SCROLL_LOCK);
CC__SAME(KEY_NUM_LOCK);
CC__SAME(KEY_PRINT_SCREEN);
CC__SAME(KEY_PAUSE);
CC__SAME(KEY_F1);
CC__SAME(KEY_F2);
CC__SAME(KEY_F3);
CC__SAME(KEY_F4);
CC__SAME(KEY_F5);
CC__SAME(KEY_F6);
CC__SAME(KEY_F7);
CC__SAME(KEY_F8);
CC__SAME(KEY_F9);
CC__SAME(KEY_F10);
CC__SAME(KEY_F11);
CC__SAME(KEY_F12);
CC__SAME(KEY_LEFT_SHIFT);
CC__SAME(KEY_LEFT_CONTROL);
CC__SAME(KEY_LEFT_ALT);
CC__SAME(KEY_LEFT_SUPER);
CC__SAME(KEY_RIGHT_SHIFT);
CC__SAME(KEY_RIGHT_CONTROL);
CC__SAME(KEY_RIGHT_ALT);
CC__SAME(KEY_RIGHT_SUPER);
CC__SAME(KEY_KB_MENU);
CC__SAME(KEY_KP_0);
CC__SAME(KEY_KP_1);
CC__SAME(KEY_KP_2);
CC__SAME(KEY_KP_3);
CC__SAME(KEY_KP_4);
CC__SAME(KEY_KP_5);
CC__SAME(KEY_KP_6);
CC__SAME(KEY_KP_7);
CC__SAME(KEY_KP_8);
CC__SAME(KEY_KP_9);
CC__SAME(KEY_KP_DECIMAL);
CC__SAME(KEY_KP_DIVIDE);
CC__SAME(KEY_KP_MULTIPLY);
CC__SAME(KEY_KP_SUBTRACT);
CC__SAME(KEY_KP_ADD);
CC__SAME(KEY_KP_ENTER);
CC__SAME(KEY_KP_EQUAL);
_Static_assert((int)CC_MOUSE_LEFT == (int)MOUSE_BUTTON_LEFT, "MOUSE_LEFT");
_Static_assert((int)CC_MOUSE_RIGHT == (int)MOUSE_BUTTON_RIGHT, "MOUSE_RIGHT");
_Static_assert((int)CC_MOUSE_MIDDLE == (int)MOUSE_BUTTON_MIDDLE,
               "MOUSE_MIDDLE");

bool CC_KeyDown(CC_Key key) { return IsKeyDown((int)key); }
bool CC_KeyPressed(CC_Key key) { return IsKeyPressed((int)key); }
bool CC_MouseDown(CC_MouseButton b) { return IsMouseButtonDown((int)b); }
bool CC_MousePressed(CC_MouseButton b) { return IsMouseButtonPressed((int)b); }

CC_Vector2 CC_MouseDelta(void) {
  Vector2 d = GetMouseDelta();
  return (CC_Vector2){d.x, d.y};
}

CC_Vector2 CC_WheelDelta(void) {
  Vector2 w = GetMouseWheelMoveV();
  return (CC_Vector2){w.x, w.y};
}

bool CC_MouseActive(void) {
  Vector2 d = GetMouseDelta();
  Vector2 w = GetMouseWheelMoveV();
  if (d.x != 0 || d.y != 0 || w.x != 0 || w.y != 0)
    return true;
  for (int b = MOUSE_BUTTON_LEFT; b <= MOUSE_BUTTON_MIDDLE; b++)
    if (IsMouseButtonPressed(b) || IsMouseButtonReleased(b))
      return true;
  return false;
}

#else /* CCOMPOSE_NO_BACKEND: no input source. */

bool CC_KeyDown(CC_Key key) {
  (void)key;
  return false;
}
bool CC_KeyPressed(CC_Key key) {
  (void)key;
  return false;
}
bool CC_MouseDown(CC_MouseButton b) {
  (void)b;
  return false;
}
bool CC_MousePressed(CC_MouseButton b) {
  (void)b;
  return false;
}
CC_Vector2 CC_MouseDelta(void) { return (CC_Vector2){0, 0}; }
CC_Vector2 CC_WheelDelta(void) { return (CC_Vector2){0, 0}; }
bool CC_MouseActive(void) { return false; }

#endif

int CC_ModsDown(void) {
  int mods = 0;
  if (CC_KeyDown(CC_KEY_LEFT_SHIFT) || CC_KeyDown(CC_KEY_RIGHT_SHIFT))
    mods |= CC_MOD_SHIFT;
  if (CC_KeyDown(CC_KEY_LEFT_CONTROL) || CC_KeyDown(CC_KEY_RIGHT_CONTROL))
    mods |= CC_MOD_CTRL;
  if (CC_KeyDown(CC_KEY_LEFT_ALT) || CC_KeyDown(CC_KEY_RIGHT_ALT))
    mods |= CC_MOD_ALT;
  if (CC_KeyDown(CC_KEY_LEFT_SUPER) || CC_KeyDown(CC_KEY_RIGHT_SUPER))
    mods |= CC_MOD_SUPER;
  return mods;
}

bool CC_ShortcutPressed(int mods, CC_Key key) {
  return CC_KeyPressed(key) && CC_ModsDown() == mods;
}
