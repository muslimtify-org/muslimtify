/* ccompose/popup.h: Popup, a floating block that closes on an outside
 * click or Escape, and Dropdown and DatePicker built on it.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_POPUP_H
#define CCOMPOSE_POPUP_H

#include "ccompose/element.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Popup - a scoped block that emits its children only while that popup
 * is open. It floats above the layout, attached by default to the
 * element it is declared in, its top left on that element's bottom
 * left, at zIndex 100 and without the parent's clipping.
 *
 *     if (CC_Clicked("Menu")) CC_PopupToggle("Menu.popup");
 *     Button("Menu", ...) {
 *         Text("Menu");
 *         Popup("Menu.popup", .backgroundColor = Color(255, 255, 255, 255),
 *               .layout = {.padding = PadAll(8)}) {
 *             Text("Item");
 *         }
 *     }
 *
 * One popup is open at a time; opening one closes any other. An open
 * popup closes on a pointer press outside it, but not on the press that
 * opened it, and on Escape. Its children stack top to bottom. Set
 * .floating.attachTo to place it elsewhere, then .floating.attachPoints
 * is yours too. */
void CC_PopupOpen(const char *id);
void CC_PopupClose(void);
void CC_PopupToggle(const char *id);
bool CC_PopupIsOpen(const char *id);

/* The runtime hook the Popup macro expands into. Returns an inactive
 * scope when the popup is closed or closes this frame. */
CC_Scope CC_OpenPopup(CC_String id, CC_ElementDeclaration decl);

#define CC_POPUP_IMPL_(scope, id_string, ...)                                  \
  for (CC_Scope scope =                                                        \
           CC_OpenPopup((id_string), (CC_ElementDeclaration){__VA_ARGS__});    \
       scope.active; CC_CloseScope(&scope))

#define Popup(id_literal, ...)                                                 \
  CC_POPUP_IMPL_(CC_SCOPE_NAME_(__COUNTER__), CC__Str(id_literal), __VA_ARGS__)

/* Dropdown - shows labels[*selected] and opens a list of every label
 * below it on a press. A press on an option sets *selected, closes the
 * list and makes CC_Dropdown return true on that frame.
 *
 *     static const char *const sizes[] = {"Small", "Medium", "Large"};
 *     static int size = 0;
 *     if (Dropdown("Size", sizes, 3, &size)) apply_size(size);
 *     Dropdown("Size", sizes, 3, &size, .popupColor = COLOR_SURFACE);
 *
 * The trigger's id is id, the list is the popup CC_IdF("%s.popup", id)
 * and option i is CC_IdI(id, i), for CC_Hovered and CC_ElementDataOf.
 * The list is at least as wide as the trigger.
 *
 * While the list is open, Up and Down move the highlight, Home and End
 * jump to the ends, Enter picks the highlighted option and Escape
 * closes. The highlight starts at the current selection. There is no
 * keyboard focus, so the keyboard cannot open the list.
 *
 * Every field is optional, zero means the default noted beside it. An
 * out of range *selected shows an empty label. Presses come from Clay's
 * pointer state, so headless tests drive it with Clay_SetPointerState. */
typedef struct {
  CC_Sizing sizing;            /* Fit() width, Fixed(32) height. */
  uint16_t fontId;             /* global font. */
  uint16_t fontSize;           /* global font size. */
  uint16_t padding;            /* left and right padding. Default 10. */
  float cornerRadius;          /* trigger and list. Default 6. */
  CC_Color color;              /* trigger background. Transparent. */
  CC_Color textColor;          /* global font color. */
  CC_Color popupColor;         /* list background. White. */
  CC_Color highlightColor;     /* textColor at 15% of its alpha. */
  CC_Color highlightTextColor; /* textColor. */
} CC_DropdownOpts;

bool CC_Dropdown(const char *id, const char *const *labels, int count,
                 int *selected, CC_DropdownOpts opts);

#define Dropdown(id, labels, count, selected, ...)                             \
  CC_Dropdown((id), (labels), (count), (selected),                             \
              (CC_DropdownOpts){__VA_ARGS__})

/* A calendar date. month is 1 to 12, day is 1 to the month's length. */
typedef struct {
  int year;
  int month;
  int day;
} CC_Date;

/* DatePicker - shows *date as YYYY-MM-DD and opens a calendar of its
 * month below it on a press. A press on a day sets *date, closes the
 * calendar and makes CC_DatePicker return true on that frame.
 *
 *     static CC_Date due = {2026, 12, 6};
 *     if (DatePicker("Due", &due)) save_due(due);
 *     DatePicker("Due", &due, .popupColor = COLOR_SURFACE, .cellSize = 28);
 *
 * The calendar is the popup CC_IdF("%s.popup", id). Its header holds
 * the buttons CC_IdF("%s.prev", id) and CC_IdF("%s.next", id), which
 * show the month before and after without changing *date. Day d is
 * CC_IdI(id, d) and weekday w, 0 for Sunday, is
 * CC_IdI(CC_IdF("%s.wd", id), w). Weeks start on Sunday, and month and
 * weekday names are English.
 *
 * While the calendar is open, Left and Right move the highlight a day,
 * Up and Down a week, Page Up and Page Down a month, and Enter picks
 * the highlighted day. Escape closes. The highlight starts at *date.
 * There is no keyboard focus, so the keyboard cannot open the calendar.
 *
 * Every field is optional, zero means the default noted beside it. An
 * invalid *date opens the calendar on the nearest valid date. Presses
 * come from Clay's pointer state, so headless tests drive it with
 * Clay_SetPointerState. */
typedef struct {
  CC_Sizing sizing;            /* trigger: Fit() width, Fixed(32) height. */
  uint16_t fontId;             /* global font. */
  uint16_t fontSize;           /* global font size. */
  uint16_t padding;            /* trigger left and right padding. 10. */
  uint16_t cellSize;           /* side of a day cell. Default 32. */
  float cornerRadius;          /* trigger, calendar and cells. Default 6. */
  CC_Color color;              /* trigger background. Transparent. */
  CC_Color textColor;          /* global font color. */
  CC_Color popupColor;         /* calendar background. White. */
  CC_Color highlightColor;     /* textColor at 15% of its alpha. */
  CC_Color highlightTextColor; /* textColor. */
  CC_Color selectedColor;      /* textColor at 35% of its alpha. */
  CC_Color selectedTextColor;  /* textColor. */
} CC_DatePickerOpts;

bool CC_DatePicker(const char *id, CC_Date *date, CC_DatePickerOpts opts);

#define DatePicker(id, date, ...)                                              \
  CC_DatePicker((id), (date), (CC_DatePickerOpts){__VA_ARGS__})

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_POPUP_H */
