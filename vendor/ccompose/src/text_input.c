/* text_input.c: single-line text field and its editing state. */

#include "internal.h"

#include <math.h>

#ifndef CCOMPOSE_NO_BACKEND
#define GetTimeForCaret() GetTime()
#else
#define GetTimeForCaret() 0.0
#endif

static size_t cc__edit_max(const CC_TextEdit *e) {
  size_t m = e->max_len ? e->max_len : CC_TEXT_EDIT_CAP - 1;
  return m > CC_TEXT_EDIT_CAP - 1 ? CC_TEXT_EDIT_CAP - 1 : m;
}

static bool cc__utf8_cont(unsigned char c) { return (c & 0xC0u) == 0x80u; }

static size_t cc__utf8_prev(const char *s, size_t i) {
  if (i == 0)
    return 0;
  do {
    --i;
  } while (i > 0 && cc__utf8_cont((unsigned char)s[i]));
  return i;
}

static size_t cc__utf8_next(const char *s, size_t len, size_t i) {
  if (i >= len)
    return len;
  do {
    ++i;
  } while (i < len && cc__utf8_cont((unsigned char)s[i]));
  return i;
}

/* Largest prefix of s, at most n bytes, that ends on a code point boundary. */
static size_t cc__utf8_fit(const char *s, size_t n) {
  size_t len = strlen(s);
  if (len <= n)
    return len;
  while (n > 0 && cc__utf8_cont((unsigned char)s[n]))
    --n;
  return n;
}

void CC_TextEditSet(CC_TextEdit *e, const char *s) {
  if (s == NULL)
    s = "";
  size_t n = cc__utf8_fit(s, cc__edit_max(e));
  memcpy(e->text, s, n);
  e->text[n] = '\0';
  e->len = n;
  e->cursor = n;
  e->all_selected = false;
}

static bool cc__edit_clear_selection(CC_TextEdit *e) {
  if (!e->all_selected)
    return false;
  e->all_selected = false;
  if (e->len == 0)
    return false;
  e->text[0] = '\0';
  e->len = e->cursor = 0;
  return true;
}

bool CC_TextEditApply(CC_TextEdit *e, CC_TextEditOp op, const char *text) {
  switch (op) {
  case CC_EDIT_INSERT: {
    bool changed = cc__edit_clear_selection(e);
    if (text == NULL || text[0] == '\0')
      return changed;
    if (e->len >= cc__edit_max(e))
      return changed;
    size_t n = cc__utf8_fit(text, cc__edit_max(e) - e->len);
    if (n == 0)
      return changed;
    memmove(e->text + e->cursor + n, e->text + e->cursor,
            e->len - e->cursor + 1);
    memcpy(e->text + e->cursor, text, n);
    e->len += n;
    e->cursor += n;
    return true;
  }
  case CC_EDIT_BACKSPACE: {
    if (cc__edit_clear_selection(e))
      return true;
    if (e->cursor == 0)
      return false;
    size_t from = cc__utf8_prev(e->text, e->cursor);
    memmove(e->text + from, e->text + e->cursor, e->len - e->cursor + 1);
    e->len -= e->cursor - from;
    e->cursor = from;
    return true;
  }
  case CC_EDIT_DELETE: {
    if (cc__edit_clear_selection(e))
      return true;
    if (e->cursor >= e->len)
      return false;
    size_t to = cc__utf8_next(e->text, e->len, e->cursor);
    memmove(e->text + e->cursor, e->text + to, e->len - to + 1);
    e->len -= to - e->cursor;
    return true;
  }
  case CC_EDIT_LEFT:
    e->all_selected = false;
    e->cursor = cc__utf8_prev(e->text, e->cursor);
    return false;
  case CC_EDIT_RIGHT:
    e->all_selected = false;
    e->cursor = cc__utf8_next(e->text, e->len, e->cursor);
    return false;
  case CC_EDIT_HOME:
    e->all_selected = false;
    e->cursor = 0;
    return false;
  case CC_EDIT_END:
    e->all_selected = false;
    e->cursor = e->len;
    return false;
  case CC_EDIT_SELECT_ALL:
    e->all_selected = e->len > 0;
    e->cursor = e->len;
    return false;
  }
  return false;
}

/* The one focused field, as an interned id. CC_StrIntern returns the same
 * chars for equal content, so pointer equality is id equality. */
static const char *cc__focus_id = NULL;

bool CC_TextInputFocused(const char *id) {
  return cc__focus_id != NULL && cc__focus_id == CC_StrIntern(id).chars;
}

/* Set by CC_TextInputFocus, cleared by the field's next read, which reports
 * FOCUSED once. */
static const char *cc__focus_pending = NULL;

void CC_TextInputBlur(void) {
  cc__focus_id = NULL;
  cc__focus_pending = NULL;
}

void CC_TextInputFocus(const char *id) {
  cc__focus_id = cc__focus_pending = CC_StrIntern(id).chars;
}

#ifndef CCOMPOSE_NO_BACKEND
static int cc__text_input_read(const char *key, bool hovered,
                               CC_TextEdit *edit) {
  int events = 0;
  if (cc__focus_pending == key) {
    cc__focus_pending = NULL;
    events |= CC_TEXT_INPUT_FOCUSED;
  }
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    if (hovered && cc__focus_id != key) {
      cc__focus_id = key;
      events |= CC_TEXT_INPUT_FOCUSED;
    } else if (!hovered && cc__focus_id == key) {
      cc__focus_id = NULL;
      events |= CC_TEXT_INPUT_BLURRED;
    }
  }
  if (cc__focus_id != key)
    return events;

  bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
  int cp;
  while ((cp = GetCharPressed()) > 0) {
    int n = 0;
    const char *utf8 = CodepointToUTF8(cp, &n);
    char buf[5] = {0};
    memcpy(buf, utf8, (size_t)n);
    if (CC_TextEditApply(edit, CC_EDIT_INSERT, buf))
      events |= CC_TEXT_INPUT_CHANGED;
  }
#define CC__KEY(k) (IsKeyPressed(k) || IsKeyPressedRepeat(k))
  if (CC__KEY(KEY_BACKSPACE) && CC_TextEditApply(edit, CC_EDIT_BACKSPACE, NULL))
    events |= CC_TEXT_INPUT_CHANGED;
  if (CC__KEY(KEY_DELETE) && CC_TextEditApply(edit, CC_EDIT_DELETE, NULL))
    events |= CC_TEXT_INPUT_CHANGED;
  if (CC__KEY(KEY_LEFT))
    CC_TextEditApply(edit, CC_EDIT_LEFT, NULL);
  if (CC__KEY(KEY_RIGHT))
    CC_TextEditApply(edit, CC_EDIT_RIGHT, NULL);
#undef CC__KEY
  if (IsKeyPressed(KEY_HOME))
    CC_TextEditApply(edit, CC_EDIT_HOME, NULL);
  if (IsKeyPressed(KEY_END))
    CC_TextEditApply(edit, CC_EDIT_END, NULL);
  if (ctrl && IsKeyPressed(KEY_A))
    CC_TextEditApply(edit, CC_EDIT_SELECT_ALL, NULL);
  if (ctrl && IsKeyPressed(KEY_V)) {
    const char *clip = GetClipboardText();
    if (clip) {
      char line[CC_TEXT_EDIT_CAP];
      size_t n = strcspn(clip, "\r\n");
      if (n > sizeof line - 1)
        n = sizeof line - 1;
      memcpy(line, clip, n);
      line[n] = '\0';
      if (CC_TextEditApply(edit, CC_EDIT_INSERT, line))
        events |= CC_TEXT_INPUT_CHANGED;
    }
  }
  if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
    events |= CC_TEXT_INPUT_SUBMITTED | CC_TEXT_INPUT_BLURRED;
    cc__focus_id = NULL;
  } else if (IsKeyPressed(KEY_ESCAPE)) {
    events |= CC_TEXT_INPUT_BLURRED;
    cc__focus_id = NULL;
  }
  return events;
}
#endif

/* Emit text[from, to) as a Text element, through the interned copy Clay
 * needs to keep for the frame. */
static void cc__text_span(const char *text, size_t from, size_t to,
                          CC_TextElementConfig cfg) {
  if (to <= from)
    return;
  char buf[CC_TEXT_EDIT_CAP];
  memcpy(buf, text + from, to - from);
  buf[to - from] = '\0';
  CC__Text(CC_StrIntern(buf), cfg);
}

int CC_TextInput(const char *id, CC_TextEdit *edit, CC_TextInputOpts opts) {
  int events = 0;
  CC_String name = CC_StrIntern(id);
#ifndef CCOMPOSE_NO_BACKEND
  events = cc__text_input_read(name.chars, CC_PointerOver(CC_SID(name)), edit);
#endif
  bool focused = cc__focus_id == name.chars;

  CC_Color text_color =
      opts.textColor.a == 0 ? cc__font_global_color : opts.textColor;
  CC_Color placeholder = opts.placeholderColor;
  if (placeholder.a == 0) {
    placeholder = text_color;
    placeholder.a *= 0.45f;
  }
  CC_Color caret = opts.caretColor.a == 0 ? text_color : opts.caretColor;
  CC_Color border =
      (focused && opts.borderFocused.a != 0) ? opts.borderFocused : opts.border;
  uint16_t font_size =
      opts.fontSize ? opts.fontSize : (uint16_t)CC_GetGlobalFontSize();
  CC_TextElementConfig cfg = {
      .fontId =
          opts.fontId
              ? opts.fontId
              : (uint16_t)(cc__font_global_id > 0 ? cc__font_global_id : 0),
      .fontSize = font_size,
      .textColor = text_color};

  CC_ElementDeclaration decl = {
      .layout = {.sizing = {.width = cc__axis_or(opts.sizing.width, Grow()),
                            .height =
                                cc__axis_or(opts.sizing.height, Fixed(40))},
                 .padding = (opts.padding.left | opts.padding.right |
                             opts.padding.top | opts.padding.bottom)
                                ? opts.padding
                                : PadSymmetric(12, 10),
                 .childAlignment = {.y = AlignYCenter()}},
      .backgroundColor = opts.background,
      .cornerRadius = RadiusAll(opts.cornerRadius),
      .border = {.color = border, .width = BorderAll(border.a ? 1 : 0)}};

  CC_Scope field = CC_OpenElement(name, CC_LEFT_TO_RIGHT, decl);
  size_t len = edit->len;
  if (edit->all_selected && len > 0) {
    CC_ElementDeclaration sel = {.layout = {.sizing = {Fit(), Fit()}},
                                 .backgroundColor = opts.selectionColor};
    CC_Scope sel_scope = CC_OpenElement((CC_String){0}, CC_LEFT_TO_RIGHT, sel);
    cc__text_span(edit->text, 0, len, cfg);
    CC_CloseScope(&sel_scope);
  } else {
    /* The caret is always laid out so focus never shifts the text, and is
     * painted only while focused and in the lit half of the blink. */
    if (focused)
      CC_RequestFrames(0);
    bool lit = focused && fmod(GetTimeForCaret(), 1.0) < 0.5;
    CC_Color paint = caret;
    if (!lit)
      paint.a = 0;
    cc__text_span(edit->text, 0, edit->cursor, cfg);
    cc__leaf(CC_LEFT_TO_RIGHT,
             (CC_ElementDeclaration){
                 .layout = {.sizing = {Fixed(2), Fixed(font_size)}},
                 .backgroundColor = paint});
    cc__text_span(edit->text, edit->cursor, len, cfg);
    if (len == 0 && opts.placeholder && opts.placeholder[0]) {
      CC_TextElementConfig ph = cfg;
      ph.textColor = placeholder;
      CC__Text(CC_StrIntern(opts.placeholder), ph);
    }
  }
  CC_CloseScope(&field);
  return events;
}
