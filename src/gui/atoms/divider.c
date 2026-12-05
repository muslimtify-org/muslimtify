#include "atoms/atoms.h"

void ui_divider(const Theme *t) {
  HDivider(.thickness = 1, .color = t->c.border);
}
