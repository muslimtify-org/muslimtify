#include "core/gui_config.h"
#include "organisms/sky_dial.h"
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
  bool dial_ok = sky_dial_init();
  if (!dial_ok) {
    fprintf(stderr, "muslimtify-gui: the sky dial shader failed to compile\n");
  }

  // vibekit: temporary wiring until the AppState drives the today screen.
  static const char *const names[5] = {"Fajr", "Dhuhr", "Asr", "Maghrib", "Isha"};
  static const char *const rules[5] = {
      "Sun 20 deg below", "Sun past zenith", "Shadow ratio", "Sunset", "Sun 18 deg below"
  };
  char time_buf[5][8] = {{0}};
  const char *times[5];
  SkyDialInput dial = {.next = -1};
  bool have_dial = false;
  Muslimtify *mt = NULL;
  if (muslimtify_open(&mt) == MUSLIMTIFY_OK) {
    MuslimtifyLocation loc;
    MuslimtifyDay day;
    if (muslimtify_get_location(mt, &loc) == MUSLIMTIFY_OK && loc.is_set &&
        muslimtify_today(mt, 0, &day) == MUSLIMTIFY_OK) {
      have_dial = true;
      dial.lat = loc.latitude;
      dial.lon = loc.longitude;
      dial.utc_offset_hours = loc.utc_offset;
      dial.next = day.next;
      for (int i = 0; i < 5; i++) {
        const MuslimtifyTime *pt = &day.prayers[i].time;
        dial.prayer_minutes[i] = pt->valid ? pt->hour * 60 + pt->minute : -1;
        snprintf(time_buf[i], sizeof time_buf[i], "%02d:%02d", pt->hour, pt->minute);
        times[i] = pt->valid ? time_buf[i] : "--:--";
      }
    }
    muslimtify_close(mt);
  }

  int frames = 0;
  int rc = 0;
  while (CC_Running()) {
    CC_Begin();
    Column(
        "Root",
        .layout = {.sizing = {Grow(), Grow()}, .padding = {SPACE_8, SPACE_8, SPACE_8, SPACE_8}},
        .backgroundColor = theme.c.surface
    ) {
      if (strcmp(screen, "today") == 0 && have_dial) {
        dial.now = time(NULL);
        Column(
            "Today",
            .layout = {
                .sizing = {Grow(), Grow()},
                .childAlignment = {.x = AlignXCenter(), .y = AlignYCenter()}
            }
        ) {
          ui_sky_dial(&theme, "today.dial", 460, &dial, names, times, rules);
        }
      } else {
        Text(
            screen,
            .fontId = font_id(FONT_DISPLAY),
            .fontSize = TYPE_DISPLAY,
            .textColor = theme.c.on_surface
        );
      }
    }
    CC_End();

    if (shot != NULL && ++frames >= SCREENSHOT_FRAMES) {
      Image img = LoadImageFromScreen();
      bool ok = ExportImage(img, shot);
      UnloadImage(img);
      rc = ok && dial_ok ? 0 : 1;
      break;
    }
  }

  sky_dial_shutdown();
  CC_Shutdown();
  return rc;
}
