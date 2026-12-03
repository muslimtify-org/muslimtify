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
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { SCREENSHOT_FRAMES = 5 };
static const float TEXT_SCALE_STEP = 0.1f;

// Ctrl+= and Ctrl+- step the text size, Ctrl+0 resets it. Returns true when it changed.
static bool handle_text_zoom(GuiConfig *cfg) {
  if (!IsKeyDown(KEY_LEFT_CONTROL) && !IsKeyDown(KEY_RIGHT_CONTROL)) {
    return false;
  }
  float scale = cfg->text_scale;
  if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
    scale += TEXT_SCALE_STEP;
  } else if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
    scale -= TEXT_SCALE_STEP;
  } else if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)) {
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

// Drawing continues this long after the last mouse input, so drag-scroll momentum can settle.
static const double IDLE_AFTER = 4.0;

// Today animates and draws every frame. The other screens draw only when an event arrives, once
// nothing on them can change by itself: no queued job, toast, blinking caret or recent mouse input.
static bool needs_frames(const AppState *s, double last_input) {
  bool typing = ui_text_field_take_focus();
  if (s->busy != BUSY_NONE) {
    return true;
  }
  if (IsWindowMinimized()) {
    return false;
  }
  return s->screen == SCREEN_TODAY || typing || GetTime() < s->toast_until ||
         GetTime() - last_input < IDLE_AFTER;
}

static bool mouse_active(void) {
  Vector2 d = GetMouseDelta();
  Vector2 w = GetMouseWheelMoveV();
  return d.x != 0 || d.y != 0 || w.x != 0 || w.y != 0 || IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
         IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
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
  double last_input = 0;
  int target_fps = TARGET_FPS;
  while (CC_Running()) {
    if (mouse_active()) {
      last_input = GetTime();
    }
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
      } else if (s.toast[0] != '\0' && GetTime() < s.toast_until) {
        ui_toast(&page, s.toast, s.toast_error);
      }
    }
    if (shot != NULL || needs_frames(&s, last_input)) {
      DisableEventWaiting();
    } else {
      EnableEventWaiting();
    }
    CC_End();
    app_run_busy(&s);

    if (theme.dark != s.cfg.prefer_dark || theme.text_scale != s.cfg.text_scale) {
      theme = theme_make(s.cfg.prefer_dark, s.cfg.text_scale);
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
