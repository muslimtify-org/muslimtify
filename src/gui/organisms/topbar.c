#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "platform.h"
#include "theme/fonts.h"
#include "tokens/tokens.h"
#include <ccompose.h>

enum { TOPBAR_H = 72, ICON_SIZE = 28, TABS_W = 300 };

static Texture2D g_icon;
static bool g_icon_tried;

static void load_icon(void) {
  g_icon_tried = true;
  char path[PLATFORM_PATH_MAX];
  if (fonts_asset_path(path, sizeof path, "muslimtify.png") == 0) {
    g_icon = CC_LoadImage(path);
  }
}

void ui_topbar_shutdown(void) {
  CC_UnloadImage(g_icon);
  g_icon = (Texture2D){0};
}

TopbarEvent ui_topbar(const Theme *t, int active) {
  static const char *const tabs[] = {"Today", "Week", "Preferences"};
  TopbarEvent ev = {.tab = -1};
  if (!g_icon_tried) {
    load_icon();
  }
  Row("topbar",
      .layout =
          {.sizing = {Grow(), Fixed(TOPBAR_H)},
           .padding = PadSymmetric(SPACE_8, 0),
           .childAlignment = {.y = AlignYCenter()}},
      .backgroundColor = theme_glass(t->c.surface),
      .border = {.color = t->c.border, .width = BorderOnly(.bottom = 1)}) {
    Row("topbar.brand",
        .layout = {
            .sizing = {Grow(), Fit()}, .childGap = SPACE_3, .childAlignment = {.y = AlignYCenter()}
        }) {
      if (g_icon.id != 0) {
        Image(
            "topbar.icon",
            ImgFit(&g_icon),
            .layout = {.sizing = {Fixed(ICON_SIZE), Fixed(ICON_SIZE)}}
        );
      }
      ui_text(t, "Muslimtify", (TextProps){.role = TEXT_HEADING});
    }
    Row("topbar.tabs", .layout = {.sizing = {Fixed(TABS_W), Fit()}}) {
      ev.tab =
          ui_segmented(t, "topbar.seg", tabs, (int)(sizeof tabs / sizeof tabs[0]), active, true);
    }
    Row("topbar.end",
        .layout = {
            .sizing = {Grow(), Fit()}, .childAlignment = {.x = AlignXEnd(), .y = AlignYCenter()}
        }) {
      ev.toggle_theme = ui_button(
          t,
          "topbar.theme",
          t->dark ? "Light mode" : "Dark mode",
          (ButtonProps){.kind = BUTTON_OUTLINE, .small = true}
      );
    }
  }
  return ev;
}
