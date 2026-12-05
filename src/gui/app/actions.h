#ifndef MUSLIMTIFY_GUI_ACTIONS_H
#define MUSLIMTIFY_GUI_ACTIONS_H

#include "muslimtify.h"

// Every function below applies one change through the library and saves it. A
// failed call returns the first error and leaves the saved config untouched.

#define ACT_ALL_PRAYERS (-1)

MuslimtifyError act_set_enabled(Muslimtify *mt, MuslimtifyPrayerType p, bool on);
MuslimtifyError act_set_adhan(Muslimtify *mt, MuslimtifyPrayerType p, bool on);
MuslimtifyError
act_add_reminder(Muslimtify *mt, MuslimtifyPrayerType p, bool after, const char *minutes);
MuslimtifyError act_remove_reminder(Muslimtify *mt, MuslimtifyPrayerType p, bool after, int index);
MuslimtifyError act_copy_reminders_to_all(Muslimtify *mt, MuslimtifyPrayerType from);
MuslimtifyError act_step_offset(Muslimtify *mt, int prayer_or_all, int delta);
MuslimtifyError act_set_adhan_file(Muslimtify *mt, const char *path);
MuslimtifyError act_set_sound(Muslimtify *mt, MuslimtifySoundMode mode);
MuslimtifyError act_set_urgency(Muslimtify *mt, MuslimtifyUrgency urgency);
MuslimtifyError act_set_manual_location(
    Muslimtify *mt, const char *lat, const char *lon, const char *timezone, const char *city,
    const char *country
);
MuslimtifyError act_set_refresh_interval(Muslimtify *mt, long long seconds);
MuslimtifyError act_set_method(Muslimtify *mt, const char *key);
MuslimtifyError act_method_from_country(Muslimtify *mt);
MuslimtifyError act_set_madhab(Muslimtify *mt, MuslimtifyMadhab madhab);
MuslimtifyError act_set_time_format(Muslimtify *mt, int format);

// System side effects: wired to controls, not run by gui_actions.
MuslimtifyError act_detect_location(Muslimtify *mt, MuslimtifyDetection *out);
MuslimtifyError act_set_gps(Muslimtify *mt, bool on, bool *has_fix);
MuslimtifyError act_notify_test(Muslimtify *mt, bool adhan);
MuslimtifyError act_adhan_stop(void);
MuslimtifyError act_daemon_install(void);
MuslimtifyError act_daemon_uninstall(void);

#endif // MUSLIMTIFY_GUI_ACTIONS_H
