#include "app/actions.h"
#include "atoms/atoms.h"
#include "molecules/molecules.h"
#include "organisms/organisms.h"
#include "screens/screens.h"
#include "tokens/tokens.h"
#include "version.h"
#include <ccompose.h>
#include <stdio.h>

enum { SECTION_COUNT = 6, INDEX_W = 200, CONTENT_MAX_W = 936 };

static const char *const SECTIONS[SECTION_COUNT] = {
    "Notifications", "Sound & delivery", "Location", "Calculation", "Service", "About"
};
static const char *const SUBTITLES[SECTION_COUNT] = {
    "Turn prayers on, add reminders before or after the adhan, and shift times.",
    "How a notification sounds and how urgently it is shown.",
    "Times are calculated on this machine. Only automatic location uses the network.",
    "The method and madhab behind every time.",
    "Checks the time once a minute, even with this window closed.",
    NULL,
};

// Toast the outcome of a library action and re-read the snapshots it changed.
static void apply(AppState *s, MuslimtifyError err, const char *ok) {
  app_toast(s, err, ok);
  app_refresh(s);
}

static void close_add(AppState *s) {
  s->adding_prayer = -1;
  s->adding_after = -1;
}

static void on_notifications(AppState *s, NotifEvent ev) {
  MuslimtifyPrayerType p = (MuslimtifyPrayerType)ev.prayer;
  const MuslimtifyPrayerSettings *ps = &s->notification.prayers[p];
  switch (ev.action) {
  case NOTIF_NONE:
    break;
  case NOTIF_ENABLED:
    apply(s, act_set_enabled(s->mt, p, !ps->enabled), NULL);
    break;
  case NOTIF_ADHAN:
    apply(s, act_set_adhan(s->mt, p, !ps->adhan_enabled), NULL);
    break;
  case NOTIF_REMOVE:
    apply(s, act_remove_reminder(s->mt, p, ev.after, ev.index), NULL);
    break;
  case NOTIF_OPEN_ADD:
    if (s->adding_prayer == ev.prayer && s->adding_after == (int)ev.after) {
      close_add(s);
    } else {
      s->adding_prayer = ev.prayer;
      s->adding_after = ev.after;
      CC_TextEditSet(&s->add_minutes[p][ev.after], "");
    }
    break;
  case NOTIF_SUBMIT_ADD: {
    MuslimtifyError err = act_add_reminder(s->mt, p, ev.after, s->add_minutes[p][ev.after].text);
    apply(s, err, NULL);
    if (err == MUSLIMTIFY_OK) {
      close_add(s);
    }
    break;
  }
  case NOTIF_CLOSE_ADD:
    close_add(s);
    break;
  case NOTIF_OFFSET:
    apply(s, act_step_offset(s->mt, ev.prayer, ev.delta), NULL);
    break;
  case NOTIF_COPY_FAJR:
    apply(
        s,
        act_copy_reminders_to_all(s->mt, MUSLIMTIFY_FAJR),
        "Copied Fajr's settings to every prayer"
    );
    break;
  }
}

static void on_sound(AppState *s, SoundEvent ev) {
  if (ev.sound >= 0 && ev.sound != (int)s->notification.sound_mode) {
    apply(s, act_set_sound(s->mt, (MuslimtifySoundMode)ev.sound), NULL);
  }
  if (ev.urgency >= 0 && ev.urgency != (int)s->notification.urgency) {
    apply(s, act_set_urgency(s->mt, (MuslimtifyUrgency)ev.urgency), NULL);
  }
  if (ev.apply_file) {
    apply(s, act_set_adhan_file(s->mt, s->adhan_file.text), "Adhan file saved");
  }
  if (ev.test) {
    app_queue(s, BUSY_TEST);
  } else if (ev.test_adhan) {
    app_queue(s, BUSY_TEST_ADHAN);
  }
  if (ev.stop_adhan) {
    app_stop_adhan(s);
  }
}

static LocationMode location_mode(const AppState *s) {
  // A queued or running job shows the mode it switches to, so the control moves on the click. A
  // GPS job that fails leaves the config as it was, and the control goes back.
  if (s->busy == BUSY_GPS_ON) {
    return LOCATION_GPS;
  }
  if (s->busy == BUSY_DETECT) {
    return LOCATION_AUTOMATIC;
  }
  if (s->location.gps) {
    return LOCATION_GPS;
  }
  return s->location_manual || !s->location.auto_detect ? LOCATION_MANUAL : LOCATION_AUTOMATIC;
}

static void on_location(AppState *s, LocationEvent ev) {
  // The segmented control has no disabled state. A switch while a job runs is dropped, since the
  // job's result would overwrite it.
  if (ev.mode >= 0 && ev.mode != (int)location_mode(s) && s->busy == BUSY_NONE) {
    s->gps_error = MUSLIMTIFY_OK;
    s->location_manual = ev.mode == LOCATION_MANUAL;
    if (ev.mode == LOCATION_GPS) {
      app_queue(s, BUSY_GPS_ON);
    } else if (s->location.gps) {
      // Automatic and Manual both read no receiver, and Automatic detects again below.
      apply(s, act_set_gps(s->mt, false, NULL), NULL);
    }
    if (ev.mode == LOCATION_AUTOMATIC) {
      app_queue(s, BUSY_DETECT);
    }
  }
  if (ev.save) {
    MuslimtifyError err = act_set_manual_location(
        s->mt, s->lat.text, s->lon.text, s->timezone.text, s->city.text, s->country.text
    );
    apply(s, err, "Location saved");
  }
  if (ev.detect) {
    s->location_manual = false;
    app_queue(s, BUSY_DETECT);
  }
  if (ev.refresh >= 0 && ev.refresh != s->location.refresh_interval) {
    apply(s, act_set_refresh_interval(s->mt, ev.refresh), NULL);
  }
}

static void on_calculation(AppState *s, CalculationEvent ev) {
  MuslimtifyMethodInfo info;
  if (ev.method >= 0 && muslimtify_method_at((size_t)ev.method, &info) == MUSLIMTIFY_OK) {
    apply(s, act_set_method(s->mt, info.key), NULL);
  }
  if (ev.from_country) {
    apply(s, act_method_from_country(s->mt), "Method chosen from your country");
  }
  if (ev.madhab >= 0 && ev.madhab != (int)s->madhab) {
    apply(s, act_set_madhab(s->mt, (MuslimtifyMadhab)ev.madhab), NULL);
  }
  if (ev.format != 0 && ev.format != s->time_format) {
    apply(s, act_set_time_format(s->mt, ev.format), NULL);
  }
}

static void about_card(const AppState *s, const Theme *t) {
  char method[160];
  const char *key = s->method.key != NULL ? s->method.key : "";
  const char *name = s->method.name != NULL ? s->method.name : "";
  if (name[0] != '\0') {
    snprintf(method, sizeof method, "Method: %s (%s)", key, name);
  } else {
    snprintf(method, sizeof method, "Method: %s", key);
  }
  Column("about", UI_CARD(t)) {
    ui_text(t, "Muslimtify " MUSLIMTIFY_VERSION, (TextProps){.role = TEXT_HEADING});
    ui_text(t, "Prayer times by libmuslim. GPLv3.", (TextProps){.role = TEXT_BODY, .alpha = 0.7f});
    ui_text(t, method, (TextProps){.role = TEXT_CAPTION, .alpha = 0.6f});
  }
}

static void section(AppState *s, const Theme *t, int i) {
  bool method_was_open = s->method_open;
  bool refresh_was_open = s->refresh_open;
  ui_section_header(t, SECTIONS[i], SUBTITLES[i]);
  switch (i) {
  case 0:
    on_notifications(
        s,
        ui_notifications_table(
            t,
            &s->day,
            &s->notification,
            s->time_format,
            s->add_minutes,
            s->adding_prayer,
            s->adding_after
        )
    );
    break;
  case 1:
    on_sound(
        s,
        ui_sound_card(
            t, &s->notification, &s->adhan_file, s->busy != BUSY_NONE, app_adhan_playing(s)
        )
    );
    break;
  case 2:
    on_location(
        s,
        ui_location_card(
            t,
            &(LocationProps){
                .location = &s->location,
                .mode = location_mode(s),
                .city = &s->city,
                .country = &s->country,
                .timezone = &s->timezone,
                .lat = &s->lat,
                .lon = &s->lon,
                .gps_error = s->gps_error,
                .refresh_open = &s->refresh_open,
                .busy = s->busy != BUSY_NONE,
            }
        )
    );
    break;
  case 3:
    on_calculation(
        s, ui_calculation_card(t, &s->method, s->madhab, s->time_format, &s->method_open)
    );
    break;
  case PREFS_SECTION_SERVICE: {
    ServiceEvent ev = ui_service_card(t, &s->daemon, s->busy != BUSY_NONE);
    if (ev.install) {
      app_queue(s, BUSY_DAEMON_INSTALL);
    } else if (ev.uninstall) {
      app_queue(s, BUSY_DAEMON_UNINSTALL);
    }
    break;
  }
  default:
    about_card(s, t);
    break;
  }
  // The dropdowns share one scroll state, so opening one closes the other.
  if (s->refresh_open && !refresh_was_open) {
    s->method_open = false;
  }
  if (s->method_open && !method_was_open) {
    s->refresh_open = false;
  }
}

// A navigation drawer: the list on the left picks one section and only that section is shown,
// so the highlight always matches the content. A section taller than the window scrolls on its
// own, from the top each time it is opened.
void screen_preferences(AppState *s, const Theme *t) {
  if (s->prefs_section < 0 || s->prefs_section >= SECTION_COUNT) {
    s->prefs_section = 0;
  }
  CC_Scroll scroll = {.offset = {0, s->prefs_scroll_y}};
  CC_ScrollUpdate(&scroll, "prefs.content", .vertical = true, .wheel = true);
  int pick = -1;
  Row("prefs",
      .layout = {
          .sizing = {Grow(), Grow()}, .padding = {SPACE_8, SPACE_8, SPACE_8, 0}, .childGap = SPACE_8
      }) {
    Column("prefs.drawer", .layout = {.sizing = {Fixed(INDEX_W), Fit()}, .childGap = SPACE_1}) {
      for (int i = 0; i < SECTION_COUNT; i++) {
        ButtonKind kind = i == s->prefs_section ? BUTTON_SOFT : BUTTON_GHOST;
        if (ui_button(
                t,
                ui_id("prefs.nav", "", i),
                SECTIONS[i],
                (ButtonProps){.kind = kind, .fill_width = true}
            )) {
          pick = i;
        }
      }
    }
    Column(
        "prefs.content",
        .clip = ClipY(scroll.offset),
        .layout = {
            .sizing = {GrowMinMax(0, CONTENT_MAX_W), Grow()},
            .padding = {.bottom = SPACE_8},
            .childGap = SPACE_3
        }
    ) {
      section(s, t, s->prefs_section);
    }
  }
  s->prefs_scroll_y = scroll.offset.y;
  if (pick >= 0 && pick != s->prefs_section) {
    s->prefs_section = pick;
    s->prefs_scroll_y = 0;
    s->method_open = false;
    s->refresh_open = false;
    close_add(s);
    if (pick == PREFS_SECTION_SERVICE) {
      app_refresh_daemon(s);
    }
  }
}
