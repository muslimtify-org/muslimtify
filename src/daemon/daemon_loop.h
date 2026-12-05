#ifndef DAEMON_LOOP_H
#define DAEMON_LOOP_H

#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Seconds to sleep until the next wall-clock minute boundary, in [1, 60].
 * Pure; exposed for unit testing. */
int seconds_until_next_minute(time_t now);

enum { DAEMON_LOCK_HELD = -1, DAEMON_LOCK_ERROR = -2 };

/* Takes the lock that lets one daemon run per user. Returns the open lock file,
 * which the caller keeps open while it runs, DAEMON_LOCK_HELD when another
 * process holds it, or DAEMON_LOCK_ERROR when the file cannot be opened or
 * locked. */
int daemon_lock(const char *path);

/* Runs the prayer-notification loop in the foreground until SIGTERM/SIGINT.
 * Calls muslimtify_run_cycle() once per wall-clock minute. Returns 0 on clean
 * shutdown, and at once when another daemon is running. */
int run_daemon_loop(void);

#ifdef __cplusplus
}
#endif

#endif /* DAEMON_LOOP_H */
