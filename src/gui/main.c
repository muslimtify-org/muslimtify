#include "core/gui_config.h"
#include "theme/fonts.h"
#include "theme/theme.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <raylib.h>
#include <stdio.h>
#include <string.h>

enum { SCREENSHOT_FRAMES = 5 };

int main(int argc, char **argv) {
  const char *shot = NULL;
  const char *screen = "today";
  const char *theme_flag = NULL;
  for (int i = 1; i < argc; i++) {
    if (strncmp(argv[i], "--screenshot=", 13) == 0) {
      shot = argv[i] + 13;
    } else if (strncmp(argv[i], "--screen=", 9) == 0) {
      screen = argv[i] + 9;
    } else if (strncmp(argv[i], "--theme=", 8) == 0) {
      theme_flag = argv[i] + 8;
    }
  }

  GuiConfig cfg;
  gui_config_load(&cfg);
  if (theme_flag != NULL) {
    cfg.prefer_dark = strcmp(theme_flag, "dark") == 0;
  }
  Theme theme = theme_make(cfg.prefer_dark);

  CC_SetWindow(WINDOW_W, WINDOW_H, "Muslimtify");
  CC_SetWindowFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
  CC_SetBackground(theme.c.surface);
  CC_Init();
  SetTargetFPS(TARGET_FPS);
  fonts_load();

  int frames = 0;
  int rc = 0;
  while (CC_Running()) {
    CC_Begin();
    Column(
        "Root",
        .layout = {.sizing = {Grow(), Grow()}, .padding = {SPACE_8, SPACE_8, SPACE_8, SPACE_8}},
        .backgroundColor = theme.c.surface
    ) {
      Text(
          screen,
          .fontId = font_id(FONT_DISPLAY),
          .fontSize = TYPE_DISPLAY,
          .textColor = theme.c.on_surface
      );
    }
    CC_End();

    if (shot != NULL && ++frames >= SCREENSHOT_FRAMES) {
      Image img = LoadImageFromScreen();
      bool ok = ExportImage(img, shot);
      UnloadImage(img);
      rc = ok ? 0 : 1;
      break;
    }
  }

  CC_Shutdown();
  return rc;
}
