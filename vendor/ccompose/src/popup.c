/* popup.c: Popup scope and the Dropdown and DatePicker built on it. */

#include "internal.h"

/* The one open popup, by id hash, 0 when none is open. armed turns true
 * once the pointer is seen not pressed this frame, so the press that
 * opened the popup does not close it again. */
static uint32_t cc__popup_open_id = 0;
static bool cc__popup_armed = false;
static int cc__popup_highlight = 0;
static CC_Date cc__date_highlight = {0};
static CC_Vector2 cc__popup_last_pointer = {0};

void cc__popup_reset(void) {
  cc__popup_open_id = 0;
  cc__popup_armed = false;
  cc__popup_highlight = 0;
  cc__date_highlight = (CC_Date){0};
}

static uint32_t cc__popup_hash(CC_String id) { return CC_SID(id).id; }

static void cc__popup_open_hash(uint32_t hash) {
  cc__popup_open_id = hash;
  cc__popup_armed = false;
}

void CC_PopupOpen(const char *id) {
  if (id != NULL)
    cc__popup_open_hash(cc__popup_hash(CC_StrIntern(id)));
}

void CC_PopupClose(void) { cc__popup_open_id = 0; }

bool CC_PopupIsOpen(const char *id) {
  return id != NULL && cc__popup_open_id != 0 &&
         cc__popup_open_id == cc__popup_hash(CC_StrIntern(id));
}

void CC_PopupToggle(const char *id) {
  if (CC_PopupIsOpen(id))
    CC_PopupClose();
  else
    CC_PopupOpen(id);
}

bool cc__popup_key(CC_Key key) {
  if (key != CC_KEY_ESCAPE || cc__popup_open_id == 0)
    return false;
  CC_PopupClose();
  return true;
}

int cc__dropdown_highlight(void) { return cc__popup_highlight; }

static int cc__clamp(int v, int lo, int hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

bool cc__dropdown_key(CC_Key key, int count, int *selected) {
  if (count <= 0 || selected == NULL)
    return false;
  int h = cc__popup_highlight;
  switch (key) {
  case CC_KEY_UP:
    h--;
    break;
  case CC_KEY_DOWN:
    h++;
    break;
  case CC_KEY_HOME:
    h = 0;
    break;
  case CC_KEY_END:
    h = count - 1;
    break;
  case CC_KEY_ENTER:
    *selected = cc__clamp(h, 0, count - 1);
    CC_PopupClose();
    return true;
  default:
    break;
  }
  cc__popup_highlight = cc__clamp(h, 0, count - 1);
  return false;
}

CC_Scope CC_OpenPopup(CC_String id, CC_ElementDeclaration decl) {
  uint32_t hash = cc__popup_hash(id);
  if (cc__popup_open_id == 0 || cc__popup_open_id != hash)
    return (CC_Scope){0};
  if (CC_KeyPressed(CC_KEY_ESCAPE))
    cc__popup_key(CC_KEY_ESCAPE);
  bool pressed =
      Clay_GetPointerState().state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME;
  if (!pressed)
    cc__popup_armed = true;
  else if (cc__popup_armed && !CC_PointerOver(CC_SID(id)))
    CC_PopupClose();
  if (cc__popup_open_id != hash)
    return (CC_Scope){0};

  if (decl.floating.attachTo == CLAY_ATTACH_TO_NONE) {
    decl.floating.attachTo = CLAY_ATTACH_TO_PARENT;
    decl.floating.attachPoints =
        (Clay_FloatingAttachPoints){.element = CLAY_ATTACH_POINT_LEFT_TOP,
                                    .parent = CLAY_ATTACH_POINT_LEFT_BOTTOM};
  }
  if (decl.floating.zIndex == 0)
    decl.floating.zIndex = 100;
  decl.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
  cc__open_element_with_id(id);
  Clay__ConfigureOpenElement(decl);
  cc__push_parent(false, &decl);
  return (CC_Scope){.active = 1};
}

static CC_Color cc__or(CC_Color c, CC_Color fallback) {
  return c.a == 0 ? fallback : c;
}

/* Text config from optional font id and size, zero meaning the global. */
static CC_TextElementConfig cc__popup_text(uint16_t font_id, uint16_t font_size,
                                           CC_Color color) {
  return (CC_TextElementConfig){
      .fontId =
          font_id ? font_id
                  : (uint16_t)(cc__font_global_id > 0 ? cc__font_global_id : 0),
      .fontSize = font_size ? font_size : (uint16_t)CC_GetGlobalFontSize(),
      .textColor = color};
}

bool CC_Dropdown(const char *id, const char *const *labels, int count,
                 int *selected, CC_DropdownOpts opts) {
  if (id == NULL || labels == NULL || count <= 0 || selected == NULL)
    return false;
  CC_String name = CC_StrIntern(id);
  const char *popup = CC_IdF("%s.popup", id);
  Clay_PointerData pointer = Clay_GetPointerState();
  bool pressed = pointer.state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME;

  if (pressed && CC_PointerOver(CC_SID(name))) {
    if (CC_PopupIsOpen(popup)) {
      CC_PopupClose();
    } else {
      CC_PopupOpen(popup);
      cc__popup_highlight = cc__clamp(*selected, 0, count - 1);
    }
  }

  CC_Color text = cc__or(opts.textColor, cc__font_global_color);
  CC_Color hl = text;
  hl.a *= 0.15f;
  hl = cc__or(opts.highlightColor, hl);
  CC_Color hl_text = cc__or(opts.highlightTextColor, text);
  CC_TextElementConfig cfg = cc__popup_text(opts.fontId, opts.fontSize, text);
  uint16_t pad = opts.padding ? opts.padding : 10;
  float radius = opts.cornerRadius > 0.0f ? opts.cornerRadius : 6.0f;
  CC_SizingAxis height = cc__axis_or(opts.sizing.height, Fixed(32));
  const char *current =
      (*selected >= 0 && *selected < count && labels[*selected] != NULL)
          ? labels[*selected]
          : "";
  CC_ElementData trigger = CC_GetElementData(CC_SID(name));
  float min_width = trigger.found ? trigger.boundingBox.width : 0.0f;

  /* Hover moves the highlight only when the pointer moved, so a resting
   * pointer does not undo the arrow keys. */
  bool moved = pointer.position.x != cc__popup_last_pointer.x ||
               pointer.position.y != cc__popup_last_pointer.y;
  cc__popup_last_pointer = pointer.position;

  bool picked = false;
  CC_Scope row =
      CC_OpenElement(name, CC_LEFT_TO_RIGHT,
                     (CC_ElementDeclaration){
                         .layout = {.sizing = {opts.sizing.width, height},
                                    .padding = {pad, pad, 0, 0},
                                    .childAlignment = {.y = CC_ALIGN_Y_CENTER}},
                         .backgroundColor = opts.color,
                         .cornerRadius = RadiusAll(radius)});
  CC__Text(CC_StrIntern(current), cfg);

  CC_Scope list = CC_OpenPopup(
      CC_StrIntern(popup),
      (CC_ElementDeclaration){
          .layout = {.sizing = {CLAY_SIZING_FIT(min_width, 0), Fit()},
                     .padding = {0, 0, 4, 4}},
          .backgroundColor = cc__or(opts.popupColor, Color(255, 255, 255, 255)),
          .cornerRadius = RadiusAll(radius)});
  if (list.active) {
    static const CC_Key keys[] = {CC_KEY_UP, CC_KEY_DOWN, CC_KEY_HOME,
                                  CC_KEY_END, CC_KEY_ENTER};
    for (size_t k = 0; k < sizeof keys / sizeof keys[0]; ++k) {
      if (CC_KeyPressed(keys[k]) && cc__dropdown_key(keys[k], count, selected))
        picked = true;
    }
    for (int i = 0; i < count; ++i) {
      CC_String option = CC_StrIntern(CC_IdI(id, i));
      bool over = CC_PointerOver(CC_SID(option));
      if (over && moved)
        cc__popup_highlight = i;
      if (over && pressed && !picked) {
        *selected = i;
        CC_PopupClose();
        picked = true;
      }
      bool lit = i == cc__popup_highlight;
      CC_TextElementConfig opt_cfg = cfg;
      opt_cfg.textColor = lit ? hl_text : text;
      CC_Scope opt = CC_OpenElement(
          option, CC_LEFT_TO_RIGHT,
          (CC_ElementDeclaration){
              .layout = {.sizing = {Grow(), height},
                         .padding = {pad, pad, 0, 0},
                         .childAlignment = {.y = CC_ALIGN_Y_CENTER}},
              .backgroundColor = lit ? hl : (CC_Color){0}});
      CC__Text(CC_StrIntern(labels[i] ? labels[i] : ""), opt_cfg);
      CC_CloseScope(&opt);
    }
    CC_CloseScope(&list);
  }
  CC_CloseScope(&row);
  return picked;
}

/* ---------- DatePicker ---------- */

static const char *const cc__month_names[] = {
    "January", "February", "March",     "April",   "May",      "June",
    "July",    "August",   "September", "October", "November", "December"};
static const char *const cc__weekday_names[] = {"Su", "Mo", "Tu", "We",
                                                "Th", "Fr", "Sa"};

static int cc__days_in_month(int year, int month) {
  static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  return month == 2 && leap ? 29 : days[cc__clamp(month, 1, 12) - 1];
}

/* 0 for Sunday, by Sakamoto's method. */
static int cc__weekday(int year, int month, int day) {
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (month < 3)
    year -= 1;
  int w = (year + year / 4 - year / 100 + year / 400 + t[month - 1] + day) % 7;
  return w < 0 ? w + 7 : w;
}

static CC_Date cc__date_clamp(CC_Date d) {
  d.month = cc__clamp(d.month, 1, 12);
  d.day = cc__clamp(d.day, 1, cc__days_in_month(d.year, d.month));
  return d;
}

static CC_Date cc__date_add_days(CC_Date d, int n) {
  d.day += n;
  while (d.day < 1) {
    if (--d.month < 1) {
      d.month = 12;
      d.year--;
    }
    d.day += cc__days_in_month(d.year, d.month);
  }
  while (d.day > cc__days_in_month(d.year, d.month)) {
    d.day -= cc__days_in_month(d.year, d.month);
    if (++d.month > 12) {
      d.month = 1;
      d.year++;
    }
  }
  return d;
}

static CC_Date cc__date_add_months(CC_Date d, int n) {
  d.month += n;
  while (d.month < 1) {
    d.month += 12;
    d.year--;
  }
  while (d.month > 12) {
    d.month -= 12;
    d.year++;
  }
  return cc__date_clamp(d);
}

CC_Date cc__datepicker_highlight(void) { return cc__date_highlight; }

bool cc__datepicker_key(CC_Key key, CC_Date *date) {
  if (date == NULL)
    return false;
  CC_Date h = cc__date_highlight;
  switch (key) {
  case CC_KEY_LEFT:
    h = cc__date_add_days(h, -1);
    break;
  case CC_KEY_RIGHT:
    h = cc__date_add_days(h, 1);
    break;
  case CC_KEY_UP:
    h = cc__date_add_days(h, -7);
    break;
  case CC_KEY_DOWN:
    h = cc__date_add_days(h, 7);
    break;
  case CC_KEY_PAGE_UP:
    h = cc__date_add_months(h, -1);
    break;
  case CC_KEY_PAGE_DOWN:
    h = cc__date_add_months(h, 1);
    break;
  case CC_KEY_ENTER:
    *date = h;
    CC_PopupClose();
    return true;
  default:
    break;
  }
  cc__date_highlight = h;
  return false;
}

/* A fixed cell holding centred text, for the header, weekdays and days. */
static void cc__date_cell(CC_String id, const char *label, float side,
                          float radius, CC_Color bg, CC_TextElementConfig cfg) {
  CC_Scope cell =
      CC_OpenElement(id, CC_LEFT_TO_RIGHT,
                     (CC_ElementDeclaration){
                         .layout = {.sizing = {Fixed(side), Fixed(side)},
                                    .childAlignment = {.x = CC_ALIGN_X_CENTER,
                                                       .y = CC_ALIGN_Y_CENTER}},
                         .backgroundColor = bg,
                         .cornerRadius = RadiusAll(radius)});
  if (label != NULL)
    CC__Text(CC_StrIntern(label), cfg);
  CC_CloseScope(&cell);
}

bool CC_DatePicker(const char *id, CC_Date *date, CC_DatePickerOpts opts) {
  if (id == NULL || date == NULL)
    return false;
  CC_String name = CC_StrIntern(id);
  const char *popup = CC_IdF("%s.popup", id);
  CC_String prev = CC_StrIntern(CC_IdF("%s.prev", id));
  CC_String next = CC_StrIntern(CC_IdF("%s.next", id));
  bool pressed =
      Clay_GetPointerState().state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME;

  if (pressed && CC_PointerOver(CC_SID(name))) {
    if (CC_PopupIsOpen(popup)) {
      CC_PopupClose();
    } else {
      CC_PopupOpen(popup);
      cc__date_highlight = cc__date_clamp(*date);
    }
  }

  CC_Color text = cc__or(opts.textColor, cc__font_global_color);
  CC_Color hl = text;
  hl.a *= 0.15f;
  hl = cc__or(opts.highlightColor, hl);
  CC_Color sel = text;
  sel.a *= 0.35f;
  sel = cc__or(opts.selectedColor, sel);
  CC_Color hl_text = cc__or(opts.highlightTextColor, text);
  CC_Color sel_text = cc__or(opts.selectedTextColor, text);
  CC_TextElementConfig cfg = cc__popup_text(opts.fontId, opts.fontSize, text);
  uint16_t pad = opts.padding ? opts.padding : 10;
  float radius = opts.cornerRadius > 0.0f ? opts.cornerRadius : 6.0f;
  float side = opts.cellSize ? (float)opts.cellSize : 32.0f;
  CC_SizingAxis height = cc__axis_or(opts.sizing.height, Fixed(32));
  /* vibekit: each date shown is interned until CC_Shutdown, bounded by
   * the dates a user visits, a fixed buffer if that ever matters. */
  const char *label =
      CC_IdF("%04d-%02d-%02d", date->year, date->month, date->day);

  bool picked = false;
  CC_Scope row =
      CC_OpenElement(name, CC_LEFT_TO_RIGHT,
                     (CC_ElementDeclaration){
                         .layout = {.sizing = {opts.sizing.width, height},
                                    .padding = {pad, pad, 0, 0},
                                    .childAlignment = {.y = CC_ALIGN_Y_CENTER}},
                         .backgroundColor = opts.color,
                         .cornerRadius = RadiusAll(radius)});
  CC__Text(CC_StrIntern(label), cfg);

  CC_Scope cal = CC_OpenPopup(
      CC_StrIntern(popup),
      (CC_ElementDeclaration){
          .layout = {.padding = {8, 8, 8, 8}},
          .backgroundColor = cc__or(opts.popupColor, Color(255, 255, 255, 255)),
          .cornerRadius = RadiusAll(radius)});
  if (cal.active) {
    if (pressed && CC_PointerOver(CC_SID(prev)))
      cc__date_highlight = cc__date_add_months(cc__date_highlight, -1);
    if (pressed && CC_PointerOver(CC_SID(next)))
      cc__date_highlight = cc__date_add_months(cc__date_highlight, 1);
    static const CC_Key keys[] = {CC_KEY_LEFT, CC_KEY_RIGHT,   CC_KEY_UP,
                                  CC_KEY_DOWN, CC_KEY_PAGE_UP, CC_KEY_PAGE_DOWN,
                                  CC_KEY_ENTER};
    for (size_t k = 0; k < sizeof keys / sizeof keys[0]; ++k) {
      if (CC_KeyPressed(keys[k]) && cc__datepicker_key(keys[k], date))
        picked = true;
    }
    CC_Date h = cc__date_highlight;
    int days = cc__days_in_month(h.year, h.month);
    int first = cc__weekday(h.year, h.month, 1);

    CC_Scope head = CC_OpenElement(
        CC_StrIntern(CC_IdF("%s.head", id)), CC_LEFT_TO_RIGHT,
        (CC_ElementDeclaration){
            .layout = {.sizing = {Grow(), Fit()},
                       .childAlignment = {.y = CC_ALIGN_Y_CENTER}}});
    cc__date_cell(prev, "<", side, radius, (CC_Color){0}, cfg);
    CC_Scope title = CC_OpenElement(
        CC_StrIntern(CC_IdF("%s.title", id)), CC_LEFT_TO_RIGHT,
        (CC_ElementDeclaration){
            .layout = {.sizing = {Grow(), Fixed(side)},
                       .childAlignment = {.x = CC_ALIGN_X_CENTER,
                                          .y = CC_ALIGN_Y_CENTER}}});
    CC__Text(
        CC_StrIntern(CC_IdF("%s %d", cc__month_names[h.month - 1], h.year)),
        cfg);
    CC_CloseScope(&title);
    cc__date_cell(next, ">", side, radius, (CC_Color){0}, cfg);
    CC_CloseScope(&head);

    CC_Scope wd_row =
        CC_OpenElement(CC_StrIntern(CC_IdF("%s.wdrow", id)), CC_LEFT_TO_RIGHT,
                       (CC_ElementDeclaration){0});
    for (int w = 0; w < 7; ++w)
      cc__date_cell(CC_StrIntern(CC_IdI(CC_IdF("%s.wd", id), w)),
                    cc__weekday_names[w], side, radius, (CC_Color){0}, cfg);
    CC_CloseScope(&wd_row);

    for (int r = 0; r < 6; ++r) {
      CC_Scope week =
          CC_OpenElement(CC_StrIntern(CC_IdI(CC_IdF("%s.week", id), r)),
                         CC_LEFT_TO_RIGHT, (CC_ElementDeclaration){0});
      for (int c = 0; c < 7; ++c) {
        int slot = r * 7 + c;
        int d = slot - first + 1;
        if (d < 1 || d > days) {
          cc__date_cell(CC_StrIntern(CC_IdI(CC_IdF("%s.blank", id), slot)),
                        NULL, side, radius, (CC_Color){0}, cfg);
          continue;
        }
        CC_String day = CC_StrIntern(CC_IdI(id, d));
        if (pressed && !picked && CC_PointerOver(CC_SID(day))) {
          *date = (CC_Date){h.year, h.month, d};
          CC_PopupClose();
          picked = true;
        }
        bool is_sel =
            date->year == h.year && date->month == h.month && date->day == d;
        bool is_hl = d == h.day;
        CC_TextElementConfig day_cfg = cfg;
        day_cfg.textColor = is_sel ? sel_text : (is_hl ? hl_text : text);
        cc__date_cell(day, CC_IdF("%d", d), side, radius,
                      is_sel ? sel : (is_hl ? hl : (CC_Color){0}), day_cfg);
      }
      CC_CloseScope(&week);
    }
    CC_CloseScope(&cal);
  }
  CC_CloseScope(&row);
  return picked;
}
