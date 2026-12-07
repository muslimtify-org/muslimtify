#include "app/app.h"
#include "atoms/atoms.h"
#include "core/gui_config.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "organisms/sky_dial.h"
#include "platform.h"
#include "screens/screens.h"
#include "theme/fonts.h"
#include "theme/theme.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <muslimtify.h>
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { SCREENSHOT_FRAMES = 5 };
static const float TEXT_SCALE_STEP = 0.1f;

// Ctrl+= and Ctrl+- step the text size, Ctrl+0 resets it. Returns true when it changed.
static bool handle_text_zoom(GuiConfig *cfg) {
  // Ctrl with any other modifier: on most layouts "+" itself needs Shift.
  if ((CC_ModsDown() & CC_MOD_CTRL) == 0) {
    return false;
  }
  float scale = cfg->text_scale;
  if (CC_KeyPressed(CC_KEY_EQUAL) || CC_KeyPressed(CC_KEY_KP_ADD)) {
    scale += TEXT_SCALE_STEP;
  } else if (CC_KeyPressed(CC_KEY_MINUS) || CC_KeyPressed(CC_KEY_KP_SUBTRACT)) {
    scale -= TEXT_SCALE_STEP;
  } else if (CC_KeyPressed(CC_KEY_ZERO) || CC_KeyPressed(CC_KEY_KP_0)) {
    scale = 1.0f;
  } else {
    return false;
  }
  // Round to one decimal so repeated steps never drift off the 0.1 grid.
  scale = (float)((int)(scale * 10.0f + 0.5f)) / 10.0f;
  scale = scale < GUI_TEXT_SCALE_MIN ? GUI_TEXT_SCALE_MIN : scale;
  scale = scale > GUI_TEXT_SCALE_MAX ? GUI_TEXT_SCALE_MAX : scale;
  if (scale == cfg->text_scale) {
    return false;
  }
  cfg->text_scale = scale;
  return true;
}

// ccompose idles between frames and keeps drawing for its own animations: a running job, a
// focused text field and scroll momentum. Today's sky animates, and a toast must disappear on time.
static void request_frames(const AppState *s) {
  if (IsWindowMinimized()) {
    return;
  }
  if (s->screen == SCREEN_TODAY) {
    CC_RequestFrames(0);
  } else if (CC_Time() < s->toast_until) {
    CC_RequestFrames(s->toast_until - CC_Time());
  }
}

static Screen parse_screen(const char *name) {
  if (strcmp(name, "week") == 0) {
    return SCREEN_WEEK;
  }
  if (strcmp(name, "preferences") == 0) {
    return SCREEN_PREFERENCES;
  }
  return SCREEN_TODAY;
}

static void set_window_icon(void) {
  char path[PLATFORM_PATH_MAX];
  if (fonts_asset_path(path, sizeof path, "muslimtify.png") != 0) {
    return;
  }
  Image icon = LoadImage(path);
  if (icon.data != NULL) {
    ImageFormat(&icon, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    SetWindowIcon(icon);
    UnloadImage(icon);
  }
}

int main(int argc, char **argv) {
  const char *shot = NULL;
  const char *screen = "today";
  const char *theme_flag = NULL;
  const char *scale_flag = NULL;
  for (int i = 1; i < argc; i++) {
    if (strncmp(argv[i], "--screenshot=", 13) == 0) {
      shot = argv[i] + 13;
    } else if (strncmp(argv[i], "--screen=", 9) == 0) {
      screen = argv[i] + 9;
    } else if (strncmp(argv[i], "--theme=", 8) == 0) {
      theme_flag = argv[i] + 8;
    } else if (strncmp(argv[i], "--text-scale=", 13) == 0) {
      scale_flag = argv[i] + 13;
    }
  }

  // raylib logs every texture and shader at INFO. Keep stderr for what needs attention.
  SetTraceLogLevel(LOG_WARNING);
  CC_SetWindow(WINDOW_W, WINDOW_H, "Muslimtify");
  CC_SetWindowFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
  CC_Init();
  set_window_icon();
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
  app_set_screen(&s, parse_screen(screen));
  if (theme_flag != NULL) {
    s.cfg.prefer_dark = strcmp(theme_flag, "dark") == 0;
  }
  if (scale_flag != NULL) {
    float v = (float)atof(scale_flag);
    if (v >= GUI_TEXT_SCALE_MIN && v <= GUI_TEXT_SCALE_MAX) {
      s.cfg.text_scale = v;
    }
  }
  Theme theme = theme_make(s.cfg.prefer_dark, s.cfg.text_scale);
  CC_SetBackground(theme.c.surface);

  time_t minute = time(NULL) / 60;
  int frames = 0;
  int rc = 0;
  int target_fps = TARGET_FPS;
  while (CC_Running()) {
    // Behind other windows the sky still turns, at a third of the frame rate.
    int fps = IsWindowFocused() || shot != NULL ? TARGET_FPS : BACKGROUND_FPS;
    if (fps != target_fps) {
      target_fps = fps;
      SetTargetFPS(fps);
    }
    time_t now_minute = time(NULL) / 60;
    if (now_minute != minute) {
      minute = now_minute;
      app_refresh(&s);
    }
    if (handle_text_zoom(&s.cfg) && gui_config_save(&s.cfg) != 0) {
      app_toast(&s, MUSLIMTIFY_ERR_CONFIG_SAVE, NULL);
    }

    theme.sky_dark = sky_begin_frame(
        &theme, s.location.latitude, s.location.longitude, s.location.utc_offset, time(NULL)
    );
    // Text on the backdrop takes the sky's palette. The light theme's sky never gets darker than
    // dusk, so in practice this is the chosen theme's palette.
    Theme page = theme_on_sky(&theme);
    // The sky backdrop belongs to Today; the other screens sit on the theme's plain surface.
    bool backdrop = s.screen == SCREEN_TODAY;
    CC_Begin();
    Draw(
        "Root",
        sky_paint_backdrop,
        &backdrop,
        .layout = {.sizing = {Grow(), Grow()}},
        .backgroundColor = page.c.surface
    ) {
      TopbarEvent top = ui_topbar(&page, s.screen);
      if (top.tab >= 0) {
        app_set_screen(&s, (Screen)top.tab);
      }
      if (top.toggle_theme) {
        s.cfg.prefer_dark = !s.cfg.prefer_dark;
        if (gui_config_save(&s.cfg) != 0) {
          app_toast(&s, MUSLIMTIFY_ERR_CONFIG_SAVE, NULL);
        }
      }
      switch (s.screen) {
      case SCREEN_TODAY:
        screen_today(&s, &page);
        break;
      case SCREEN_WEEK:
        screen_week(&s, &page);
        break;
      case SCREEN_PREFERENCES:
      case SCREEN_COUNT:
        screen_preferences(&s, &page);
        break;
      }
      if (app_adhan_playing(&s)) {
        ui_toast(&page, "Playing the adhan", false);
      } else if (s.busy != BUSY_NONE) {
        ui_toast(&page, "Working...", false);
      } else if (s.toast[0] != '\0' && CC_Time() < s.toast_until) {
        ui_toast(&page, s.toast, s.toast_error);
      }
    }
    if (shot != NULL) {
      CC_RequestFrames(0);
    } else {
      request_frames(&s);
    }
    CC_End();

    if (theme.dark != s.cfg.prefer_dark || theme.text_scale != s.cfg.text_scale) {
      theme = theme_make(s.cfg.prefer_dark, s.cfg.text_scale);
      CC_SetBackground(theme.c.surface);
    }

    if (shot != NULL && ++frames >= SCREENSHOT_FRAMES) {
      rc = CC_Screenshot(shot) && dial_ok ? 0 : 1;
      break;
    }
  }

  app_close(&s);
  ui_topbar_shutdown();
  sky_dial_shutdown();
  CC_Shutdown();
  return rc;
}
