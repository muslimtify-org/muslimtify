#!/bin/sh
# Atoms and molecules stay pure, and colour literals live only in tokens/.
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
exit $status
