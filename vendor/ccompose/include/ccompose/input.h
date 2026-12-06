/* ccompose/input.h: Keyboard and mouse state for the current frame.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_INPUT_H
#define CCOMPOSE_INPUT_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Input
 * =========================================================================
 *
 * These read the keyboard and mouse state of the current frame so apps
 * need not include raylib.h. The CC_KEY_* and CC_MOUSE_* values equal
 * raylib's. Headless builds (CCOMPOSE_NO_BACKEND) have no input source, so
 * every query returns false or {0, 0}.
 *
 *     if (CC_ShortcutPressed(CC_MOD_CTRL, CC_KEY_EQUAL)) zoom_in();
 */

typedef enum {
  CC_KEY_NULL = 0,
  CC_KEY_APOSTROPHE = 39,
  CC_KEY_COMMA = 44,
  CC_KEY_MINUS = 45,
  CC_KEY_PERIOD = 46,
  CC_KEY_SLASH = 47,
  CC_KEY_ZERO = 48,
  CC_KEY_ONE = 49,
  CC_KEY_TWO = 50,
  CC_KEY_THREE = 51,
  CC_KEY_FOUR = 52,
  CC_KEY_FIVE = 53,
  CC_KEY_SIX = 54,
  CC_KEY_SEVEN = 55,
  CC_KEY_EIGHT = 56,
  CC_KEY_NINE = 57,
  CC_KEY_SEMICOLON = 59,
  CC_KEY_EQUAL = 61,
  CC_KEY_A = 65,
  CC_KEY_B = 66,
  CC_KEY_C = 67,
  CC_KEY_D = 68,
  CC_KEY_E = 69,
  CC_KEY_F = 70,
  CC_KEY_G = 71,
  CC_KEY_H = 72,
  CC_KEY_I = 73,
  CC_KEY_J = 74,
  CC_KEY_K = 75,
  CC_KEY_L = 76,
  CC_KEY_M = 77,
  CC_KEY_N = 78,
  CC_KEY_O = 79,
  CC_KEY_P = 80,
  CC_KEY_Q = 81,
  CC_KEY_R = 82,
  CC_KEY_S = 83,
  CC_KEY_T = 84,
  CC_KEY_U = 85,
  CC_KEY_V = 86,
  CC_KEY_W = 87,
  CC_KEY_X = 88,
  CC_KEY_Y = 89,
  CC_KEY_Z = 90,
  CC_KEY_LEFT_BRACKET = 91,
  CC_KEY_BACKSLASH = 92,
  CC_KEY_RIGHT_BRACKET = 93,
  CC_KEY_GRAVE = 96,
  CC_KEY_SPACE = 32,
  CC_KEY_ESCAPE = 256,
  CC_KEY_ENTER = 257,
  CC_KEY_TAB = 258,
  CC_KEY_BACKSPACE = 259,
  CC_KEY_INSERT = 260,
  CC_KEY_DELETE = 261,
  CC_KEY_RIGHT = 262,
  CC_KEY_LEFT = 263,
  CC_KEY_DOWN = 264,
  CC_KEY_UP = 265,
  CC_KEY_PAGE_UP = 266,
  CC_KEY_PAGE_DOWN = 267,
  CC_KEY_HOME = 268,
  CC_KEY_END = 269,
  CC_KEY_CAPS_LOCK = 280,
  CC_KEY_SCROLL_LOCK = 281,
  CC_KEY_NUM_LOCK = 282,
  CC_KEY_PRINT_SCREEN = 283,
  CC_KEY_PAUSE = 284,
  CC_KEY_F1 = 290,
  CC_KEY_F2 = 291,
  CC_KEY_F3 = 292,
  CC_KEY_F4 = 293,
  CC_KEY_F5 = 294,
  CC_KEY_F6 = 295,
  CC_KEY_F7 = 296,
  CC_KEY_F8 = 297,
  CC_KEY_F9 = 298,
  CC_KEY_F10 = 299,
  CC_KEY_F11 = 300,
  CC_KEY_F12 = 301,
  CC_KEY_LEFT_SHIFT = 340,
  CC_KEY_LEFT_CONTROL = 341,
  CC_KEY_LEFT_ALT = 342,
  CC_KEY_LEFT_SUPER = 343,
  CC_KEY_RIGHT_SHIFT = 344,
  CC_KEY_RIGHT_CONTROL = 345,
  CC_KEY_RIGHT_ALT = 346,
  CC_KEY_RIGHT_SUPER = 347,
  CC_KEY_KB_MENU = 348,
  CC_KEY_KP_0 = 320,
  CC_KEY_KP_1 = 321,
  CC_KEY_KP_2 = 322,
  CC_KEY_KP_3 = 323,
  CC_KEY_KP_4 = 324,
  CC_KEY_KP_5 = 325,
  CC_KEY_KP_6 = 326,
  CC_KEY_KP_7 = 327,
  CC_KEY_KP_8 = 328,
  CC_KEY_KP_9 = 329,
  CC_KEY_KP_DECIMAL = 330,
  CC_KEY_KP_DIVIDE = 331,
  CC_KEY_KP_MULTIPLY = 332,
  CC_KEY_KP_SUBTRACT = 333,
  CC_KEY_KP_ADD = 334,
  CC_KEY_KP_ENTER = 335,
  CC_KEY_KP_EQUAL = 336
} CC_Key;

typedef enum {
  CC_MOUSE_LEFT = 0,
  CC_MOUSE_RIGHT = 1,
  CC_MOUSE_MIDDLE = 2
} CC_MouseButton;

enum { CC_MOD_SHIFT = 1, CC_MOD_CTRL = 2, CC_MOD_ALT = 4, CC_MOD_SUPER = 8 };

/* True while the key is held this frame. */
bool CC_KeyDown(CC_Key key);

/* True on the frame the key went down, without auto-repeat. */
bool CC_KeyPressed(CC_Key key);

/* OR of the CC_MOD_* flags whose left or right key is held. */
int CC_ModsDown(void);

/* True when the key is pressed this frame while the held modifiers are
 * exactly mods, so Ctrl+Shift+Z does not fire a Ctrl+Z shortcut. */
bool CC_ShortcutPressed(int mods, CC_Key key);

/* True while the mouse button is held this frame. */
bool CC_MouseDown(CC_MouseButton button);

/* True on the frame the mouse button went down. */
bool CC_MousePressed(CC_MouseButton button);

/* Pointer movement since the last frame, in pixels. */
CC_Vector2 CC_MouseDelta(void);

/* Wheel movement this frame, y is the usual vertical wheel. */
CC_Vector2 CC_WheelDelta(void);

/* True when the mouse moved, the wheel moved, or the left, right or middle
 * button was pressed or released this frame. */
bool CC_MouseActive(void);

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_INPUT_H */
