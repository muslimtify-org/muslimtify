#include "atoms/atoms.h"
#include "organisms/organisms.h"
#include "tokens/tokens.h"
#include <ccompose.h>

enum { STATUS_DOT = 8, STATUS_LABEL_W = 160 };

static void status_row(const Theme *t, const char *id, const char *label, bool on) {
  Row(id,
      .layout = {
          .sizing = {Grow(), Fit()}, .childGap = SPACE_2, .childAlignment = {.y = AlignYCenter()}
      }) {
    Row(ui_id(id, "dot", -1),
        .layout = {.sizing = {Fixed(STATUS_DOT), Fixed(STATUS_DOT)}},
        .backgroundColor = on ? t->c.primary : t->c.disabled,
        .cornerRadius = RadiusAll(STATUS_DOT / 2)) {}
    Row(ui_id(id, "label", -1), .layout = {.sizing = {Fixed(STATUS_LABEL_W), Fit()}}) {
      ui_text(t, label, (TextProps){.role = TEXT_BODY});
    }
    ui_text(t, on ? "Yes" : "No", (TextProps){.role = TEXT_BODY_STRONG});
  }
}

ServiceEvent ui_service_card(const Theme *t, const MuslimtifyDaemonStatus *status, bool busy) {
  ServiceEvent ev = {0};
  Column("svc", UI_CARD(t)) {
    Column("svc.status", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_2}) {
      status_row(t, "svc.installed", "Installed", status->installed);
      status_row(t, "svc.enabled", "Enabled at login", status->enabled);
      status_row(t, "svc.running", "Running now", status->running);
    }
    Row("svc.actions", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_2}) {
      ev.install = status->installed ? ui_button(
                                           t,
                                           "svc.install",
                                           "Reinstall",
                                           (ButtonProps){.kind = BUTTON_OUTLINE, .disabled = busy}
                                       )
                                     : ui_button(
                                           t,
                                           "svc.install",
                                           "Install",
                                           (ButtonProps){.kind = BUTTON_PRIMARY, .disabled = busy}
                                       );
      ev.uninstall = ui_button(
          t,
          "svc.uninstall",
          "Uninstall",
          (ButtonProps){.kind = BUTTON_DANGER, .disabled = busy || !status->installed}
      );
    }
    ui_text(t, "Settings are saved in", (TextProps){.role = TEXT_CAPTION, .alpha = 0.6f});
    ui_text(t, muslimtify_config_path(), (TextProps){.role = TEXT_LABEL});
  }
  return ev;
}
