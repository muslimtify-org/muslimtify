#define WIN32_LEAN_AND_MEAN

#include "muslimtify_cycle.h"

#include <windows.h>

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd_line, int show_cmd) {
  (void)instance;
  (void)prev_instance;
  (void)cmd_line;
  (void)show_cmd;

  // A run still playing an adhan when the next one starts would send every
  // notification again, so one run at a time per session.
  HANDLE once = CreateMutexW(NULL, FALSE, L"Local\\muslimtify-service");
  if (once != NULL && GetLastError() == ERROR_ALREADY_EXISTS) {
    CloseHandle(once);
    return 0;
  }
  int rc = muslimtify_run_cycle(NULL) == MUSLIMTIFY_OK ? 0 : 1;
  if (once != NULL)
    CloseHandle(once);
  return rc;
}
