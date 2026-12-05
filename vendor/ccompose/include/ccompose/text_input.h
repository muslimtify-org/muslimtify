/* ccompose/text_input.h: Single-line text input and its editing state.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_TEXT_INPUT_H
#define CCOMPOSE_TEXT_INPUT_H

#include "ccompose/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Text input
 *
 * CC_TextEdit is the editing state of one single-line field. It is plain
 * data the caller owns, so the same state survives across frames and can
 * be driven without a window (tests call CC_TextEditApply directly).
 * Text is UTF-8; cursor moves and deletes step over whole code points. */
#define CC_TEXT_EDIT_CAP 256

typedef struct {
  char text[CC_TEXT_EDIT_CAP]; /* always NUL terminated */
  size_t len;                  /* bytes in text, excluding the NUL */
  size_t cursor;               /* byte offset, on a code point boundary */
  size_t max_len;              /* 0 = CC_TEXT_EDIT_CAP - 1 */
  bool all_selected;           /* select-all is the only selection */
} CC_TextEdit;

typedef enum {
  CC_EDIT_INSERT, /* insert `text` at the cursor (replaces a selection) */
  CC_EDIT_BACKSPACE,
  CC_EDIT_DELETE,
  CC_EDIT_LEFT,
  CC_EDIT_RIGHT,
  CC_EDIT_HOME,
  CC_EDIT_END,
  CC_EDIT_SELECT_ALL,
} CC_TextEditOp;

/* Replace the whole content (truncated at max_len on a code point
 * boundary), cursor at the end, selection cleared. */
void CC_TextEditSet(CC_TextEdit *e, const char *s);

/* Apply one edit. `text` is used by CC_EDIT_INSERT only (may be NULL
 * otherwise). Returns true when the content changed. */
bool CC_TextEditApply(CC_TextEdit *e, CC_TextEditOp op, const char *text);

typedef enum {
  CC_TEXT_INPUT_CHANGED = 1,
  CC_TEXT_INPUT_SUBMITTED = 2, /* Enter pressed while focused */
  CC_TEXT_INPUT_FOCUSED = 4,
  CC_TEXT_INPUT_BLURRED = 8, /* click outside, Escape, or Enter */
} CC_TextInputEvent;

typedef struct {
  CC_Sizing sizing;   /* defaults: Grow() x Fixed(40) */
  CC_Padding padding; /* default PadSymmetric(12, 10) */
  CC_Color background;
  CC_Color border;
  CC_Color borderFocused;    /* defaults to border */
  CC_Color textColor;        /* defaults to the global font color */
  CC_Color placeholderColor; /* defaults to textColor at 45% alpha */
  CC_Color caretColor;       /* defaults to textColor */
  CC_Color selectionColor;   /* background of select-all text */
  float cornerRadius;
  uint16_t fontId;         /* 0 = global font */
  uint16_t fontSize;       /* 0 = global size */
  const char *placeholder; /* shown while empty, may be NULL */
} CC_TextInputOpts;

/* Declare a single-line text field. Clicking it takes keyboard focus;
 * clicking elsewhere, Escape or Enter releases it. While focused it reads
 * typed characters, Backspace, Delete, Left, Right, Home, End, Ctrl+A and
 * Ctrl+V (clipboard). Returns a bitmask of CC_TextInputEvent for this
 * frame. In headless builds it lays out the same elements and reads no
 * keys. */
int CC_TextInput(const char *id, CC_TextEdit *edit, CC_TextInputOpts opts);

#define TextInput(id, edit, ...)                                               \
  CC_TextInput((id), (edit), (CC_TextInputOpts){__VA_ARGS__})

/* True while the field with this id has keyboard focus. */
bool CC_TextInputFocused(const char *id);

/* Drop keyboard focus from whichever field has it. */
void CC_TextInputBlur(void);

/* Give keyboard focus to the field with this id, for a field that just
 * appeared. Its next CC_TextInput reports CC_TEXT_INPUT_FOCUSED once. */
void CC_TextInputFocus(const char *id);

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_TEXT_INPUT_H */
