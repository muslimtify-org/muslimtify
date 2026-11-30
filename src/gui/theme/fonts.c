#include "theme/fonts.h"
#include "platform.h"
#include <ccompose.h>
#include <stdio.h>
#include <stdlib.h>

static uint16_t g_fonts[FONT_ROLE_COUNT];

static int resolve_font(char *dst, size_t dst_size, const char *leaf) {
  const char *prefixes[] = {
      "/usr/local/share/muslimtify/fonts",
      "/usr/share/muslimtify/fonts",
      NULL,
      NULL,
      "assets/fonts",
      "../assets/fonts",
      "../../assets/fonts",
  };

  char xdg_path[PLATFORM_PATH_MAX];
  const char *xdg_data = getenv("XDG_DATA_HOME");
  if (xdg_data != NULL && snprintf(
                              xdg_path,
                              sizeof(xdg_path),
                              "%s%cmuslimtify%cfonts",
                              xdg_data,
                              PLATFORM_PATH_SEP,
                              PLATFORM_PATH_SEP
                          ) < (int)sizeof(xdg_path)) {
    prefixes[2] = xdg_path;
  }

  char exe_path[PLATFORM_PATH_MAX];
  const char *exe = platform_exe_dir();
  if (exe[0] != '\0' && snprintf(
                            exe_path,
                            sizeof(exe_path),
                            "%s%c..%cshare%cmuslimtify%cfonts",
                            exe,
                            PLATFORM_PATH_SEP,
                            PLATFORM_PATH_SEP,
                            PLATFORM_PATH_SEP,
                            PLATFORM_PATH_SEP
                        ) < (int)sizeof(exe_path)) {
    prefixes[3] = exe_path;
  }

  for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); i++) {
    if (prefixes[i] == NULL) {
      continue;
    }
    int n = snprintf(dst, dst_size, "%s%c%s", prefixes[i], PLATFORM_PATH_SEP, leaf);
    if (n < 0 || (size_t)n >= dst_size) {
      continue;
    }
    if (platform_file_exists(dst)) {
      return 0;
    }
  }
  return -1;
}

static void load_role(FontRole role, const char *leaf, int base_size) {
  char path[PLATFORM_PATH_MAX];
  if (resolve_font(path, sizeof(path), leaf) != 0) {
    fprintf(stderr, "muslimtify-gui: %s not found, using default font\n", leaf);
    return;
  }
  int id = CC_LoadFont(path, base_size);
  if (id < 0) {
    fprintf(stderr, "muslimtify-gui: failed to load %s, using default font\n", path);
    return;
  }
  g_fonts[role] = (uint16_t)id;
}

void fonts_load(void) {
  load_role(FONT_BODY, "manrope/manrope-regular.ttf", 32);
  load_role(FONT_BODY_MEDIUM, "manrope/manrope-medium.ttf", 32);
  load_role(FONT_BODY_SEMIBOLD, "manrope/manrope-semi-bold.ttf", 32);
  load_role(FONT_DISPLAY, "vollkorn/vollkorn.ttf", 64);
}

uint16_t font_id(FontRole role) {
  return g_fonts[role];
}
