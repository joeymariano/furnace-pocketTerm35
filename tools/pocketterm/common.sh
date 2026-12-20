#!/usr/bin/env bash
# common.sh - shared helpers for the PocketTerm35 scripts. Source it.

PT_HOST="${PT_HOST:-joey@joeypocketterm35.local}"
PT_DIR="${PT_DIR:-furnace-dev}"  # relative to the remote home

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

# Start the built Furnace on the Pi's own screen (not the SSH session),
# passing along any arguments. Fails, showing the log, if it exits at once.
launch_furnace_on_pi() {
  echo "==> launching on the PocketTerm screen"
  ssh "$PT_HOST" bash -s -- "$PT_DIR" "$@" <<'REMOTE'
set -euo pipefail
DIR="$HOME/$1"; shift
export XDG_RUNTIME_DIR="/run/user/$(id -u)"
export WAYLAND_DISPLAY=wayland-0
# known working on this Pi: SDL through XWayland (Wayland backend was unreliable)
export SDL_VIDEODRIVER=x11
export DISPLAY=:0
cd "$DIR"
nohup "$DIR/build/furnace" "$@" >"$DIR/run.log" 2>&1 </dev/null &
sleep 2
if ! pgrep -x furnace >/dev/null; then
  echo "furnace exited early, log follows:" >&2; cat "$DIR/run.log" >&2; exit 1
fi
if grep -q incomplete "$DIR/run.log"; then
  echo "warning: Furnace loaded a backup settings file (see run.log)" >&2
fi
echo "furnace running (log: ~/${DIR#$HOME/}/run.log)"
REMOTE
}
