#include "actions.h"
#include "parse.h"
#include <stdlib.h>

// Save after a setter succeeded. A failed setter or save drops the unsaved
// change so the handle keeps matching the file.
static MuslimtifyError commit(Muslimtify *mt, MuslimtifyError err) {
  if (err == MUSLIMTIFY_OK) {
    err = muslimtify_save(mt);
  }
  if (err != MUSLIMTIFY_OK) {
    muslimtify_reload(mt);
  }
  return err;
}

// Take up changes made elsewhere before editing, so the save does not undo them.
static MuslimtifyError fresh(Muslimtify *mt) {
  return muslimtify_reload(mt);
}

static int cmp_desc(const void *a, const void *b) {
  return *(const int *)b - *(const int *)a;
}

static int cmp_asc(const void *a, const void *b) {
  return *(const int *)a - *(const int *)b;
}

static MuslimtifyError
store_list(Muslimtify *mt, MuslimtifyPrayerType p, bool after, const int *v, size_t n) {
  return after ? muslimtify_set_prayer_after_reminders(mt, p, v, n)
               : muslimtify_set_prayer_reminders(mt, p, v, n);
}

MuslimtifyError act_set_enabled(Muslimtify *mt, MuslimtifyPrayerType p, bool on) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_prayer_enabled(mt, p, on));
}

MuslimtifyError act_set_adhan(Muslimtify *mt, MuslimtifyPrayerType p, bool on) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_prayer_adhan(mt, p, on));
}

MuslimtifyError
act_add_reminder(Muslimtify *mt, MuslimtifyPrayerType p, bool after, const char *minutes) {
  int m = 0;
  MuslimtifyError err = parse_minutes(minutes, &m);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  err = fresh(mt);
  MuslimtifyNotification n;
  if (err == MUSLIMTIFY_OK) {
    err = muslimtify_get_notification(mt, &n);
  }
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  int list[MUSLIMTIFY_MAX_REMINDERS + 1];
  const int *cur = after ? n.prayers[p].after_reminders : n.prayers[p].reminders;
  size_t count = (size_t)(after ? n.prayers[p].after_reminder_count : n.prayers[p].reminder_count);
  for (size_t i = 0; i < count; i++) {
    if (cur[i] == m) {
      return MUSLIMTIFY_ERR_INVALID_REMINDER;
    }
    list[i] = cur[i];
  }
  if (count >= MUSLIMTIFY_MAX_REMINDERS) {
    return MUSLIMTIFY_ERR_TOO_MANY_REMINDERS;
  }
  list[count++] = m;
  qsort(list, count, sizeof(int), after ? cmp_asc : cmp_desc);
  return commit(mt, store_list(mt, p, after, list, count));
}

MuslimtifyError act_remove_reminder(Muslimtify *mt, MuslimtifyPrayerType p, bool after, int index) {
  MuslimtifyNotification n;
  MuslimtifyError err = fresh(mt);
  if (err == MUSLIMTIFY_OK) {
    err = muslimtify_get_notification(mt, &n);
  }
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  int list[MUSLIMTIFY_MAX_REMINDERS];
  const int *cur = after ? n.prayers[p].after_reminders : n.prayers[p].reminders;
  int count = after ? n.prayers[p].after_reminder_count : n.prayers[p].reminder_count;
  if (index < 0 || index >= count) {
    return MUSLIMTIFY_ERR_INVALID_ARG;
  }
  size_t out = 0;
  for (int i = 0; i < count; i++) {
    if (i != index) {
      list[out++] = cur[i];
    }
  }
  return commit(mt, store_list(mt, p, after, list, out));
}

MuslimtifyError act_copy_reminders_to_all(Muslimtify *mt, MuslimtifyPrayerType from) {
  MuslimtifyNotification n;
  MuslimtifyError err = fresh(mt);
  if (err == MUSLIMTIFY_OK) {
    err = muslimtify_get_notification(mt, &n);
  }
  const MuslimtifyPrayerSettings *src = &n.prayers[from];
  for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT && err == MUSLIMTIFY_OK; i++) {
    MuslimtifyPrayerType p = (MuslimtifyPrayerType)i;
    if (p == from) {
      continue;
    }
    err = muslimtify_set_prayer_enabled(mt, p, src->enabled);
    if (err == MUSLIMTIFY_OK) {
      err = muslimtify_set_prayer_adhan(mt, p, src->adhan_enabled);
    }
    if (err == MUSLIMTIFY_OK) {
      err = muslimtify_set_prayer_reminders(mt, p, src->reminders, (size_t)src->reminder_count);
    }
    if (err == MUSLIMTIFY_OK) {
      err = muslimtify_set_prayer_after_reminders(
          mt, p, src->after_reminders, (size_t)src->after_reminder_count
      );
    }
  }
  return commit(mt, err);
}

MuslimtifyError act_step_offset(Muslimtify *mt, int prayer_or_all, int delta) {
  MuslimtifyNotification n;
  MuslimtifyError err = fresh(mt);
  if (err == MUSLIMTIFY_OK) {
    err = muslimtify_get_notification(mt, &n);
  }
  for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT && err == MUSLIMTIFY_OK; i++) {
    if (prayer_or_all == ACT_ALL_PRAYERS || prayer_or_all == i) {
      err = muslimtify_set_prayer_offset(mt, (MuslimtifyPrayerType)i, n.prayers[i].offset + delta);
    }
  }
  return commit(mt, err);
}

MuslimtifyError act_set_adhan_file(Muslimtify *mt, const char *path) {
  if (path == NULL || path[0] == '\0') {
    return MUSLIMTIFY_ERR_INVALID_VALUE;
  }
  MuslimtifyError err = fresh(mt);
  for (int i = 0; i < MUSLIMTIFY_PRAYER_COUNT && err == MUSLIMTIFY_OK; i++) {
    err = muslimtify_set_prayer_adhan_file(mt, (MuslimtifyPrayerType)i, path);
  }
  return commit(mt, err);
}

MuslimtifyError act_set_sound(Muslimtify *mt, MuslimtifySoundMode mode) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_sound_mode(mt, mode));
}

MuslimtifyError act_set_urgency(Muslimtify *mt, MuslimtifyUrgency urgency) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_urgency(mt, urgency));
}

MuslimtifyError act_set_manual_location(
    Muslimtify *mt, const char *lat, const char *lon, const char *timezone, const char *city,
    const char *country
) {
  double la = 0;
  double lo = 0;
  MuslimtifyError err = parse_double(lat, &la);
  if (err == MUSLIMTIFY_OK) {
    err = parse_double(lon, &lo);
  }
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  err = fresh(mt);
  // set_coordinates resets city, country and timezone, so they follow it.
  if (err == MUSLIMTIFY_OK) {
    err = muslimtify_set_coordinates(mt, la, lo);
  }
  if (err == MUSLIMTIFY_OK && city && city[0] != '\0') {
    err = muslimtify_set_city(mt, city);
  }
  if (err == MUSLIMTIFY_OK && country && country[0] != '\0') {
    err = muslimtify_set_country(mt, country);
  }
  if (err == MUSLIMTIFY_OK && timezone && timezone[0] != '\0') {
    err = muslimtify_set_timezone(mt, timezone);
  }
  return commit(mt, err);
}

MuslimtifyError act_set_refresh_interval(Muslimtify *mt, long long seconds) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_refresh_interval(mt, seconds));
}

MuslimtifyError act_set_method(Muslimtify *mt, const char *key) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_method(mt, key));
}

MuslimtifyError act_method_from_country(Muslimtify *mt) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_method_from_country(mt));
}

MuslimtifyError act_set_madhab(Muslimtify *mt, MuslimtifyMadhab madhab) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_madhab(mt, madhab));
}

MuslimtifyError act_set_time_format(Muslimtify *mt, int format) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_time_format(mt, format));
}

MuslimtifyError act_detect_location(Muslimtify *mt, MuslimtifyDetection *out) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_detect_location(mt, out));
}

MuslimtifyError act_set_gps(Muslimtify *mt, bool on, bool *has_fix) {
  MuslimtifyError err = fresh(mt);
  if (err != MUSLIMTIFY_OK) {
    return err;
  }
  return commit(mt, muslimtify_set_gps(mt, on, has_fix));
}

MuslimtifyError act_notify_test(Muslimtify *mt, bool adhan) {
  return muslimtify_notify_test(mt, adhan, NULL);
}

MuslimtifyError act_adhan_stop(void) {
  return muslimtify_adhan_stop();
}

MuslimtifyError act_daemon_install(void) {
  return muslimtify_daemon_install(NULL);
}

MuslimtifyError act_daemon_uninstall(void) {
  return muslimtify_daemon_uninstall(NULL);
}
