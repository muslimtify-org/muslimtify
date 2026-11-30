#ifndef MUSLIMTIFY_GUI_SCREENS_H
#define MUSLIMTIFY_GUI_SCREENS_H

#include "app/app.h"
#include "theme/theme.h"

// Lays out the screen and applies its events to s.
void screen_today(AppState *s, const Theme *t);
void screen_week(AppState *s, const Theme *t);
void screen_preferences(AppState *s, const Theme *t);

#endif
