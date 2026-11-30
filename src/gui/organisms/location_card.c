#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "tokens/tokens.h"
#include <ccompose.h>
#include <stdio.h>

enum { REFRESH_COUNT = 5, NOTE_DOT = 8 };

static const char *const REFRESH_LABELS[REFRESH_COUNT] = {
    "Never", "Every hour", "Every 6 hours", "Every 12 hours", "Every 24 hours"
};
static const long long REFRESH_SECONDS[REFRESH_COUNT] = {0, 3600, 21600, 43200, 86400};

LocationMode location_mode(const AppState *s) {
  if (s->location.gps) {
    return LOCATION_GPS;
  }
  return s->location_manual || !s->location.auto_detect ? LOCATION_MANUAL : LOCATION_AUTOMATIC;
}

// A field that only shows its value, for the modes where the location is detected.
static void shown_field(const Theme *t, const char *id, const char *label, const char *value) {
  Column(id, .layout = {.sizing = {Grow(), Fit()}, .childGap = 6}) {
    ui_text(t, label, (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
    Row(ui_id(id, "box", -1),
        .layout =
            {.sizing = {Grow(), Fixed(40)},
             .padding = PadSymmetric(12, 0),
             .childAlignment = {.y = AlignYCenter()}},
        .backgroundColor = theme_alpha(t->c.surface_alt, 0.4f),
        .cornerRadius = RadiusAll(RADIUS_SM),
        .border = {.color = t->c.border, .width = BorderAll(1)}) {
      ui_text(t, value[0] != '\0' ? value : "-", (TextProps){.role = TEXT_BODY, .alpha = 0.6f});
    }
  }
}

static void
location_field(const Theme *t, bool manual, const char *id, const char *label, CC_TextEdit *e) {
  if (manual) {
    ui_field(t, id, label, e, NULL, NULL);
  } else {
    shown_field(t, id, label, e->text);
  }
}

static void gps_note(const Theme *t, MuslimtifyError err) {
  Row("loc.gps",
      .layout = {.sizing = {Grow(), Fit()}, .padding = PadAll(SPACE_3), .childGap = SPACE_2},
      .backgroundColor = t->c.surface,
      .cornerRadius = RadiusAll(RADIUS_MD),
      .border = {.color = t->c.error, .width = BorderAll(1)}) {
    Column("loc.gps.dotbox", .layout = {.padding = {.top = 5}}) {
      Row("loc.gps.dot",
          .layout = {.sizing = {Fixed(NOTE_DOT), Fixed(NOTE_DOT)}},
          .backgroundColor = t->c.error,
          .cornerRadius = RadiusAll(NOTE_DOT / 2)) {}
    }
    Column("loc.gps.text", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_1}) {
      ui_text(t, "GPS is not available", (TextProps){.role = TEXT_LABEL, .color = t->c.error});
      ui_text(t, muslimtify_get_error(err), (TextProps){.role = TEXT_CAPTION, .alpha = 0.75f});
    }
  }
}

static const char *mode_caption(LocationMode mode) {
  switch (mode) {
  case LOCATION_AUTOMATIC:
    return "Detected from your IP address with ipinfo.io.";
  case LOCATION_GPS:
    return "Read from your GPS receiver through gpsd.";
  case LOCATION_MANUAL:
    break;
  }
  return "Typed in by you. Nothing is looked up.";
}

LocationEvent ui_location_card(const Theme *t, AppState *s) {
  static const char *const modes[] = {"Automatic", "GPS", "Manual"};
  LocationEvent ev = {.mode = -1, .refresh = -1};
  LocationMode mode = location_mode(s);
  bool manual = mode == LOCATION_MANUAL;
  int selected = -1;
  for (int i = 0; i < REFRESH_COUNT; i++) {
    if (REFRESH_SECONDS[i] == s->location.refresh_interval) {
      selected = i;
    }
  }
  Column("loc", UI_CARD(t)) {
    Column("loc.source", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_2}) {
      ev.mode = ui_segmented(t, "loc.mode", modes, 3, (int)mode, false);
      ui_text(t, mode_caption(mode), (TextProps){.role = TEXT_CAPTION, .alpha = 0.7f});
    }
    if (s->gps_error != MUSLIMTIFY_OK) {
      gps_note(t, s->gps_error);
    }
    Row("loc.r1", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_4}) {
      location_field(t, manual, "loc.city", "City", &s->city);
      location_field(t, manual, "loc.country", "Country", &s->country);
    }
    location_field(t, manual, "loc.tz", "Timezone", &s->timezone);
    Row("loc.r2", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_4}) {
      location_field(t, manual, "loc.lat", "Latitude", &s->lat);
      location_field(t, manual, "loc.lon", "Longitude", &s->lon);
    }
    Column("loc.refresh", .layout = {.sizing = {Grow(), Fit()}, .childGap = 6}) {
      ui_text(t, "Check again", (TextProps){.role = TEXT_LABEL, .alpha = 0.7f});
      int pick = ui_dropdown(
          t,
          "loc.refresh.dd",
          "Custom interval",
          REFRESH_LABELS,
          REFRESH_COUNT,
          selected,
          &s->refresh_open
      );
      if (pick >= 0) {
        ev.refresh = REFRESH_SECONDS[pick];
      }
    }
    Row("loc.actions", .layout = {.sizing = {Grow(), Fit()}, .childGap = SPACE_2}) {
      ev.save = ui_button(
          t, "loc.save", "Save location", (ButtonProps){.kind = BUTTON_PRIMARY, .disabled = !manual}
      );
      ev.detect = ui_button(t, "loc.detect", "Detect now", (ButtonProps){.kind = BUTTON_OUTLINE});
    }
  }
  return ev;
}
