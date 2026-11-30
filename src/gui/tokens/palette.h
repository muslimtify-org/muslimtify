#ifndef MUSLIMTIFY_GUI_PALETTE_H
#define MUSLIMTIFY_GUI_PALETTE_H

#include <ccompose.h>

typedef struct {
  CC_Color primary, on_primary, secondary, on_secondary;
  CC_Color surface, on_surface, surface_alt, on_surface_alt;
  CC_Color container, on_container, container_alt, on_container_alt;
  CC_Color accent, on_accent, disabled, border, error, on_error;
} Palette;

extern const Palette PALETTE_LIGHT;
extern const Palette PALETTE_DARK;

#endif
