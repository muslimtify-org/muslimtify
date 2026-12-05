#ifndef MUSLIMTIFY_GUI_ATOMS_H
#define MUSLIMTIFY_GUI_ATOMS_H

#include "theme/theme.h"
#include <ccompose.h>
#include <stdbool.h>

typedef enum {
  TEXT_DISPLAY,
  TEXT_TITLE,
  TEXT_HEADING,
  TEXT_BODY,
  TEXT_BODY_STRONG,
  TEXT_LABEL,
  TEXT_CAPTION,
  TEXT_MICRO,
  TEXT_EYEBROW
} TextRole;
typedef struct {
  TextRole role;
  CC_Color color; // all zero means on_surface
  float alpha;    // 0 means 1
  bool strong;    // semibold, for the roles set in the body font
} TextProps;
void ui_text(const Theme *t, const char *s, TextProps p);

typedef enum {
  BUTTON_PRIMARY,
  BUTTON_SOFT,
  BUTTON_OUTLINE,
  BUTTON_GHOST,
  BUTTON_DANGER
} ButtonKind;
typedef struct {
  ButtonKind kind;
  bool fill_width;
  bool small;
  bool disabled;
} ButtonProps;
// True on click.
bool ui_button(const Theme *t, const char *id, const char *label, ButtonProps p);

typedef enum { CHIP_FILLED, CHIP_OUTLINE } ChipKind;
// True on click.
bool ui_chip(const Theme *t, const char *id, const char *label, ChipKind kind);

// True when clicked, the caller flips its flag.
bool ui_toggle(const Theme *t, const char *id, bool on);
void ui_divider(const Theme *t);
// Returns the CC_TextInputEvent bitmask.
int ui_text_field(
    const Theme *t, const char *id, CC_TextEdit *e, const char *placeholder, bool fill_width
);
// True when a text field had keyboard focus since the last call. Its caret blinks, so the window
// keeps drawing while one has focus.
bool ui_text_field_take_focus(void);

// "<id>.<suffix>" or "<id>.<suffix><index>" for index >= 0. The result is only valid until the
// fifth call after this one, which is enough because ccompose interns an id as soon as it sees it.
const char *ui_id(const char *id, const char *suffix, int index);

#endif
