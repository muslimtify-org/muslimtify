#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "tokens/tokens.h"
#include <ccompose.h>

SoundEvent ui_sound_card(
    const Theme *t, const MuslimtifyNotification *n, CC_TextEdit *adhan_file, bool busy,
    bool adhan_playing
) {
  static const char *const sounds[] = {"Adhan", "Default", "Off"};
  static const char *const urgencies[] = {"Low", "Normal", "Critical"};
  SoundEvent ev = {.sound = -1, .urgency = -1};
  Column("sound", UI_CARD(t)) {
    Row("sound.modes", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_6}) {
      Column("sound.mode", .layout = {.childGap = SPACE_2}) {
        ui_text(t, "Sound", (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
        ev.sound = ui_segmented(t, "sound.mode.seg", sounds, 3, (int)n->sound_mode, false);
      }
      Column("sound.urgency", .layout = {.childGap = SPACE_2}) {
        ui_text(t, "Urgency", (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
        ev.urgency = ui_segmented(t, "sound.urgency.seg", urgencies, 3, (int)n->urgency, false);
      }
    }
    Column("sound.file", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_2}) {
      ui_text(t, "Adhan file", (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
      Row("sound.file.row",
          .layout = {
              .sizing = {Grow(), Fit()},
              .childGap = SPACE_2,
              .childAlignment = {.y = AlignYCenter()}
          }) {
        int in = ui_text_field(
            t, "sound.file.field", adhan_file, "Path to an audio file (mp3, wav, ogg)", true
        );
        bool empty = adhan_file->len == 0;
        bool apply = ui_button(
            t, "sound.file.apply", "Apply", (ButtonProps){.kind = BUTTON_SOFT, .disabled = empty}
        );
        ev.apply_file = !empty && (apply || (in & CC_TEXT_INPUT_SUBMITTED) != 0);
      }
    }
    Row("sound.tests", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_2}) {
      ev.test = ui_button(
          t, "sound.test", "Send test", (ButtonProps){.kind = BUTTON_OUTLINE, .disabled = busy}
      );
      if (adhan_playing) {
        ev.stop_adhan =
            ui_button(t, "sound.stop", "Stop adhan", (ButtonProps){.kind = BUTTON_DANGER});
      } else {
        ev.test_adhan = ui_button(
            t,
            "sound.testadhan",
            "Test with adhan",
            (ButtonProps){.kind = BUTTON_OUTLINE, .disabled = busy}
        );
      }
    }
  }
  return ev;
}
