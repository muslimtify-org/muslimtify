#ifndef MUSLIMTIFY_GUI_TOKENS_H
#define MUSLIMTIFY_GUI_TOKENS_H

// Spacing scale, in pixels.
enum {
  SPACE_1 = 4,
  SPACE_2 = 8,
  SPACE_3 = 12,
  SPACE_4 = 16,
  SPACE_5 = 20,
  SPACE_6 = 24,
  SPACE_8 = 32,
  SPACE_12 = 48,
};

// Corner radii.
enum { RADIUS_SM = 8, RADIUS_MD = 10, RADIUS_LG = 14, RADIUS_XL = 18, RADIUS_PILL = 999 };

// Type scale, in pixels.
enum {
  TYPE_DISPLAY = 44,
  TYPE_TITLE = 30,
  TYPE_HEADING = 23,
  TYPE_BODY = 17,
  TYPE_LABEL = 15,
  TYPE_CAPTION = 14,
  TYPE_MICRO = 13,
};

// Font roles, resolved to ccompose font ids by theme/fonts.c.
typedef enum {
  FONT_BODY,
  FONT_BODY_MEDIUM,
  FONT_BODY_SEMIBOLD,
  FONT_DISPLAY,
  FONT_ROLE_COUNT
} FontRole;

// Opacity of glass panels over the sky backdrop.
#define GLASS_ALPHA 0.6f

// Window.
enum { WINDOW_W = 1280, WINDOW_H = 860, TARGET_FPS = 30, BACKGROUND_FPS = 10 };

#endif
