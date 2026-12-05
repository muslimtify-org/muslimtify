#include "daemon_loop.h"

// muslimtifyd, the program the muslimtify.service user unit runs. The CLI and
// the desktop app both install that unit, so either one is enough for
// notifications.
int main(void) {
  return run_daemon_loop();
}
