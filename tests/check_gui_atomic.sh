#!/bin/sh
# Atoms and molecules stay pure, colour literals live only in tokens/, and the GUI talks to
# ccompose through its CC_ names, never Clay_ or CLAY_ directly.
# Usage: check_gui_atomic.sh <repo root>
gui="$1/src/gui"
status=0
for dir in atoms molecules; do
  [ -d "$gui/$dir" ] || continue
  for f in $(find "$gui/$dir" -name '*.c' -o -name '*.h'); do
    if grep -nE '^[[:space:]]*#[[:space:]]*include[[:space:]]*"(muslimtify\.h|app/)' "$f" | sed "s|^|$f:|" | grep .; then
      status=1
    fi
  done
done
for f in $(find "$gui" -path "$gui/tokens" -prune -o \( -name '*.c' -o -name '*.h' \) -print); do
  if grep -nE 'Color\(|\(CC_Color\)\{[[:space:]]*[0-9]|0x[0-9A-Fa-f]{6}\b' "$f" | sed "s|^|$f:|" | grep .; then
    status=1
  fi
done
for f in $(find "$gui" -name '*.c' -o -name '*.h'); do
  if grep -nE '\b(Clay_|CLAY_)[A-Za-z_]' "$f" | sed "s|^|$f:|" | grep .; then
    status=1
  fi
done
exit $status
