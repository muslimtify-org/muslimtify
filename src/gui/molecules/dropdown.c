#include "molecules/molecules.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"

enum {
  DROPDOWN_ROW_H = 32,
  DROPDOWN_PAD = 4,
  DROPDOWN_MAX_ROWS = 8,
  DROPDOWN_MIN_W = 160,
  CARET_ROWS = 5
};

int ui_dropdown(
    const Theme *t, const char *id, const char *label, const char *const *items, int count,
    int selected, bool *open
) {
  // Only one list is open at a time, so one scroll state serves every dropdown.
  static CC_Scroll scroll;
  int picked = -1;
  bool has_sel = selected >= 0 && selected < count;
  const char *list_id = CC_StrIntern(ui_id(id, "list", -1)).chars;

  if (CC_Clicked(id)) {
    *open = !*open;
    scroll = (CC_Scroll){0};
  } else if (*open && CC__MousePressedThisFrame() && !CC_Hovered(list_id)) {
    *open = false;
  }

  Button(
      id,
      .layout =
          {.sizing = {Grow(), Fixed(40)},
           .padding = PadSymmetric(12, 0),
           .childGap = SPACE_2,
           .childAlignment = {.y = AlignYCenter()}},
      .backgroundColor = t->c.surface,
      .cornerRadius = RadiusAll(RADIUS_SM),
      .border = {.color = *open ? t->c.primary : t->c.border, .width = BorderAll(1)}
  ) {
    Row(ui_id(id, "text", -1), .layout = {.sizing = {Grow(), Fit()}}) {
      Text(
          has_sel ? items[selected] : label,
          .fontId = font_id(FONT_BODY),
          .fontSize = theme_font_size(t, TYPE_BODY),
          .textColor = has_sel ? t->c.on_surface : theme_alpha(t->c.on_surface, 0.45f)
      );
    }
    // The fonts hold no arrow glyph, so the caret is a triangle of one pixel rows.
    Column(ui_id(id, "caret", -1), .layout = {.childAlignment = {.x = AlignXCenter()}}) {
      for (int r = 0; r < CARET_ROWS; r++) {
        Row(ui_id(id, "caret", r),
            .layout = {.sizing = {Fixed((float)(2 * (CARET_ROWS - r) - 1)), Fixed(1)}},
            .backgroundColor = theme_alpha(t->c.on_surface, 0.55f)) {}
      }
    }
  }

  if (!*open) {
    return -1;
  }
  float w = Clay_GetElementData(CC_SID(CC_StrIntern(id))).boundingBox.width;
  int rows = count < DROPDOWN_MAX_ROWS ? count : DROPDOWN_MAX_ROWS;
  CC_ScrollUpdate(&scroll, list_id, .vertical = true, .wheel = true);
  Column(
      list_id,
      .layout =
          {.sizing =
               {Fixed(w > 0 ? w : DROPDOWN_MIN_W), Fixed(rows * DROPDOWN_ROW_H + 2 * DROPDOWN_PAD)},
           .padding = PadAll(DROPDOWN_PAD)},
      .backgroundColor = t->c.container,
      .cornerRadius = RadiusAll(RADIUS_SM),
      .border = {.color = t->c.border, .width = BorderAll(1)},
      .clip = ClipY(scroll.offset),
      .floating = {
          .attachTo = CC_ATTACH_TO_ELEMENT_WITH_ID,
          .parentId = CC_SID(CC_StrIntern(id)).id,
          .attachPoints =
              {.element = CC_ATTACH_POINT_LEFT_TOP, .parent = CC_ATTACH_POINT_LEFT_BOTTOM},
          .offset = {0, 4},
          .zIndex = 50
      }
  ) {
    for (int i = 0; i < count; i++) {
      const char *rid = ui_id(id, "item", i);
      CC_Color fill = i == selected ? t->c.secondary : theme_alpha(t->c.surface, 0);
      Button(
          rid,
          .layout =
              {.sizing = {Grow(), Fixed(DROPDOWN_ROW_H)},
               .padding = PadSymmetric(8, 0),
               .childAlignment = {.y = AlignYCenter()}},
          .backgroundColor = fill,
          .cornerRadius = RadiusAll(RADIUS_SM - 2)
      ) {
        Text(
            items[i],
            .fontId = font_id(FONT_BODY),
            .fontSize = theme_font_size(t, TYPE_BODY),
            .textColor = i == selected ? t->c.on_secondary : t->c.on_container
        );
      }
      if (CC_Clicked(rid)) {
        picked = i;
        *open = false;
      }
    }
  }
  return picked;
}
