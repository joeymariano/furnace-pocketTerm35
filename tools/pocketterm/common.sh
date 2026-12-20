#!/usr/bin/env bash
# common.sh - shared helpers for the PocketTerm35 scripts. Source it.

PT_HOST="${PT_HOST:-joey@joeypocketterm35.local}"

# Close Furnace on the Pi and wait until it's gone.
# First ask nicely (like closing the window), so it saves its settings.
# If it's still open after 5 seconds it's waiting on a dialog such as
# "Unsaved changes! Save before quitting?", so force it closed: during
# development there is no song worth keeping.
quit_furnace_on_pi() {
  ssh "$PT_HOST" bash -s <<'REMOTE'
pkill -x furnace 2>/dev/null || exit 0
for i in $(seq 10); do
  pgrep -x furnace >/dev/null || exit 0
  sleep 0.5
done
echo "Furnace was waiting on a dialog: forcing it closed"
pkill -KILL -x furnace 2>/dev/null || true
while pgrep -x furnace >/dev/null; do sleep 0.2; done
REMOTE
}
