#ifndef MUSLIMTIFY_GUI_MOLECULES_H
#define MUSLIMTIFY_GUI_MOLECULES_H

#include "atoms/atoms.h"

// Returns the clicked index, or -1.
int ui_segmented(
    const Theme *t, const char *id, const char *const *options, int count, int active,
    bool fill_width
);
// Label above a text field, optional suffix inside it and a hint below. Returns the
// CC_TextInputEvent bitmask. suffix and hint may be NULL.
int ui_field(
    const Theme *t, const char *id, const char *label, CC_TextEdit *e, const char *suffix,
    const char *hint
);
// "-" value "+"; returns -1, 0 or +1.
int ui_stepper(const Theme *t, const char *id, const char *value);
// A field-looking button that shows items[selected], or label when nothing is selected, and
// opens a floating list. Clicking the button toggles *open, a pick or a click outside closes it.
// Returns the picked index or -1.
int ui_dropdown(
    const Theme *t, const char *id, const char *label, const char *const *items, int count,
    int selected, bool *open
);
typedef struct {
  int year, month, day;
} UiDate;
typedef struct {
  bool open;
  int year, month; // the month the calendar shows
} DatePicker;
// A field-looking button showing *value that opens a month calendar below it, Monday first.
// Clicking a day sets *value and closes it, as does a click outside. Returns true on a pick.
bool ui_date_picker(const Theme *t, const char *id, UiDate *value, DatePicker *p);
// Floating on the root, bottom centre.
void ui_toast(const Theme *t, const char *message, bool error);
void ui_section_header(const Theme *t, const char *title, const char *subtitle);

#endif
