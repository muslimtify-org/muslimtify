#include "app/app.h"
#include "atoms/atoms.h"
#include "core/gui_config.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "organisms/sky_dial.h"
#include "screens/screens.h"
#include "theme/fonts.h"
#include "theme/theme.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <muslimtify.h>
#include <raylib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

enum { SCREENSHOT_FRAMES = 5 };

static Screen parse_screen(const char *name) {
  if (strcmp(name, "week") == 0) {
    return SCREEN_WEEK;
  }
  if (strcmp(name, "preferences") == 0) {
    return SCREEN_PREFERENCES;
  }
  return SCREEN_TODAY;
}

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

  CC_SetWindow(WINDOW_W, WINDOW_H, "Muslimtify");
  CC_SetWindowFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
  CC_Init();
  SetTargetFPS(TARGET_FPS);
  fonts_load();
  bool dial_ok = sky_dial_init();
  if (!dial_ok) {
    fprintf(stderr, "muslimtify-gui: the sky dial shader failed to compile\n");
  }

  static AppState s;
  MuslimtifyError err = app_open(&s);
  if (err != MUSLIMTIFY_OK) {
    fprintf(stderr, "muslimtify-gui: %s\n", muslimtify_get_error(err));
    sky_dial_shutdown();
    CC_Shutdown();
    return 1;
  }
  s.screen = parse_screen(screen);
  if (theme_flag != NULL) {
    s.cfg.prefer_dark = strcmp(theme_flag, "dark") == 0;
  }
  Theme theme = theme_make(s.cfg.prefer_dark);
  CC_SetBackground(theme.c.surface);

  time_t minute = time(NULL) / 60;
  int frames = 0;
  int rc = 0;
  while (CC_Running()) {
    time_t now_minute = time(NULL) / 60;
    if (now_minute != minute) {
      minute = now_minute;
      app_refresh(&s);
    }

    CC_Begin();
    Column("Root", .layout = {.sizing = {Grow(), Grow()}}, .backgroundColor = theme.c.surface) {
      TopbarEvent top = ui_topbar(&theme, s.screen);
      if (top.tab >= 0) {
        s.screen = (Screen)top.tab;
      }
      if (top.toggle_theme) {
        s.cfg.prefer_dark = !s.cfg.prefer_dark;
        if (gui_config_save(&s.cfg) != 0) {
          app_toast(&s, MUSLIMTIFY_ERR_CONFIG_SAVE, NULL);
        }
      }
      switch (s.screen) {
      case SCREEN_TODAY:
        screen_today(&s, &theme);
        break;
      case SCREEN_WEEK:
      case SCREEN_PREFERENCES:
      case SCREEN_COUNT:
        // vibekit: placeholder until the Week and Preferences screens land in their own tasks.
        Column("placeholder", .layout = {.padding = PadAll(SPACE_12)}) {
          ui_text(
              &theme,
              s.screen == SCREEN_WEEK ? "Week" : "Preferences",
              (TextProps){.role = TEXT_DISPLAY}
          );
        }
        break;
      }
      if (s.busy != BUSY_NONE) {
        ui_toast(&theme, "Working...", false);
      } else if (s.toast[0] != '\0' && GetTime() < s.toast_until) {
        ui_toast(&theme, s.toast, s.toast_error);
      }
    }
    CC_End();
    app_run_busy(&s);

    if (theme.dark != s.cfg.prefer_dark) {
      theme = theme_make(s.cfg.prefer_dark);
      CC_SetBackground(theme.c.surface);
    }

    if (shot != NULL && ++frames >= SCREENSHOT_FRAMES) {
      Image img = LoadImageFromScreen();
      bool ok = ExportImage(img, shot);
      UnloadImage(img);
      rc = ok && dial_ok ? 0 : 1;
      break;
    }
  }

  app_close(&s);
  ui_topbar_shutdown();
  sky_dial_shutdown();
  CC_Shutdown();
  return rc;
}
