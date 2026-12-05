#define _POSIX_C_SOURCE 200809L

#include "daemon_loop.h"
#include "test_report.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void test_seconds_until_next_minute(void) {
  report_result("minute boundary -> full minute", seconds_until_next_minute(0) == 60);
  report_result("one second before boundary -> 1", seconds_until_next_minute(59) == 1);
  report_result("mid-minute -> remaining", seconds_until_next_minute(30) == 30);
  report_result("next boundary -> full minute", seconds_until_next_minute(60) == 60);
  report_result("arbitrary epoch stays in [1,60]", seconds_until_next_minute(1719500000) >= 1 &&
                                                       seconds_until_next_minute(1719500000) <= 60);
}

// The lock is per process, so a second daemon is played by a child process.
static int lock_in_child(const char *path) {
  pid_t pid = fork();
  if (pid == 0)
    _exit(daemon_lock(path) == DAEMON_LOCK_HELD ? 0 : 1);
  int status = 0;
  return pid > 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) ? WEXITSTATUS(status) : 2;
}

static void test_daemon_lock(void) {
  char dir[] = "/tmp/mt_lock_XXXXXX";
  if (!mkdtemp(dir)) {
    report_result("temporary directory created", false);
    return;
  }
  char path[64];
  snprintf(path, sizeof(path), "%s/daemon.lock", dir);

  int fd = daemon_lock(path);
  report_result("first daemon takes the lock", fd >= 0);
  report_result("second daemon finds it held", lock_in_child(path) == 0);
  close(fd);
  report_result("the lock is free once the first lets go", lock_in_child(path) == 1);
  report_result("a missing directory is an error",
                daemon_lock("/no/such/dir/daemon.lock") == DAEMON_LOCK_ERROR);
  unlink(path);
  rmdir(dir);
}

int main(void) {
  printf("test_seconds_until_next_minute\n");
  test_seconds_until_next_minute();
  printf("test_daemon_lock\n");
  test_daemon_lock();
  if (failures == 0) {
    printf("All %d tests passed.\n", total);
    return 0;
  }
  printf("%d/%d tests failed.\n", failures, total);
  return 1;
}
