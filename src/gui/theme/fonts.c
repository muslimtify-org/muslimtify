#include "theme/fonts.h"
#include "platform.h"
#include <ccompose.h>
#include <stdio.h>
#include <stdlib.h>

static uint16_t g_fonts[FONT_ROLE_COUNT];

int fonts_asset_path(char *dst, size_t dst_size, const char *leaf) {
  const char *prefixes[] = {
      "/usr/local/share/muslimtify",
      "/usr/share/muslimtify",
      NULL,
      NULL,
      "assets",
      "../assets",
      "../../assets",
  };

  char xdg_path[PLATFORM_PATH_MAX];
  const char *xdg_data = getenv("XDG_DATA_HOME");
  if (xdg_data != NULL &&
      snprintf(xdg_path, sizeof(xdg_path), "%s%cmuslimtify", xdg_data, PLATFORM_PATH_SEP) <
          (int)sizeof(xdg_path)) {
    prefixes[2] = xdg_path;
  }

  char exe_path[PLATFORM_PATH_MAX];
  const char *exe = platform_exe_dir();
  if (exe[0] != '\0' && snprintf(
                            exe_path,
                            sizeof(exe_path),
                            "%s%c..%cshare%cmuslimtify",
                            exe,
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

// Atlas sizes: the largest size each family is drawn at, at the largest text scale, so text
// only ever shrinks from the atlas (ccompose mipmaps it) and never blurs from upscaling.
enum { FONT_BODY_BASE = 32, FONT_DISPLAY_BASE = 72 };

static void load_role(FontRole role, const char *leaf, int base_size) {
  char path[PLATFORM_PATH_MAX];
  if (fonts_asset_path(path, sizeof(path), leaf) != 0) {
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
  load_role(FONT_BODY, "fonts/manrope/manrope-regular.ttf", FONT_BODY_BASE);
  load_role(FONT_BODY_MEDIUM, "fonts/manrope/manrope-medium.ttf", FONT_BODY_BASE);
  load_role(FONT_BODY_SEMIBOLD, "fonts/manrope/manrope-semi-bold.ttf", FONT_BODY_BASE);
  load_role(FONT_DISPLAY, "fonts/vollkorn/vollkorn.ttf", FONT_DISPLAY_BASE);
}

uint16_t font_id(FontRole role) {
  return g_fonts[role];
}
