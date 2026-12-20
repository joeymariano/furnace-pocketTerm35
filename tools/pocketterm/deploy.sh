#!/usr/bin/env bash
# deploy.sh - sync this tree to the PocketTerm35, build it there, and run it
# on the device's own screen.
#
# usage: tools/pocketterm/deploy.sh [--sync-only] [--no-run] [--clean] [-- furnace args...]
#
# env overrides:
#   PT_HOST  (default joey@joeypocketterm35.local)
#   PT_DIR   (default furnace-dev, relative to the remote home)
#   PT_JOBS  (default 4)

set -euo pipefail

PT_HOST="${PT_HOST:-joey@joeypocketterm35.local}"
PT_DIR="${PT_DIR:-furnace-dev}"
PT_JOBS="${PT_JOBS:-4}"

SYNC_ONLY=0
RUN=1
CLEAN=0
while [ $# -gt 0 ]; do
  case "$1" in
    --sync-only) SYNC_ONLY=1 ;;
    --no-run) RUN=0 ;;
    --clean) CLEAN=1 ;;
    --) shift; break ;;
    -h|--help) sed -n '2,11p' "$0"; exit 0 ;;
    *) echo "unknown option: $1" >&2; exit 1 ;;
  esac
  shift
done
FURNACE_ARGS=("$@")

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"

echo "==> syncing $ROOT -> $PT_HOST:$PT_DIR/src"
ssh "$PT_HOST" "mkdir -p '$PT_DIR/src' '$PT_DIR/build'"
rsync -az --delete \
  --exclude='/.git' --exclude='.git' \
  --exclude='/build*/' \
  --filter=':- .gitignore' \
  "$ROOT/" "$PT_HOST:$PT_DIR/src/"

[ "$SYNC_ONLY" = 1 ] && exit 0

echo "==> building on $PT_HOST (make -j$PT_JOBS)"
ssh "$PT_HOST" bash -s -- "$PT_DIR" "$PT_JOBS" "$CLEAN" <<'EOF'
set -euo pipefail
DIR="$HOME/$1"; JOBS="$2"; CLEAN="$3"
# quit Furnace first: Joey prefers seeing it close as the sign a build started.
# wait for it to exit, since it saves its settings on the way out
pkill -x furnace 2>/dev/null || true
while pgrep -x furnace >/dev/null; do sleep 0.5; done
[ "$CLEAN" = 1 ] && rm -rf "$DIR/build" && mkdir -p "$DIR/build"
LAUNCHER=()
command -v ccache >/dev/null && LAUNCHER=(-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
# re-run configure every time (cheap once cached) so ccache is picked up
# as soon as it gets installed
cmake -S "$DIR/src" -B "$DIR/build" \
  -DCMAKE_BUILD_TYPE=Release \
  -DSYSTEM_SDL2=ON \
  -DUSE_GLES=ON \
  -DWITH_RENDER_OPENGL1=OFF \
  -DPOCKETTERM=ON \
  "${LAUNCHER[@]+"${LAUNCHER[@]}"}" >/dev/null
make -C "$DIR/build" -j"$JOBS" furnace
EOF

[ "$RUN" = 1 ] || exit 0

echo "==> launching on the PocketTerm screen"
ssh "$PT_HOST" bash -s -- "$PT_DIR" "${FURNACE_ARGS[@]+"${FURNACE_ARGS[@]}"}" <<'EOF'
set -euo pipefail
DIR="$HOME/$1"; shift
pkill -x furnace 2>/dev/null && sleep 1 || true
export XDG_RUNTIME_DIR="/run/user/$(id -u)"
export WAYLAND_DISPLAY=wayland-0
# known working on this Pi: SDL through XWayland (Wayland backend was unreliable)
export SDL_VIDEODRIVER=x11
export DISPLAY=:0
cd "$DIR"
nohup "$DIR/build/furnace" "$@" >"$DIR/run.log" 2>&1 </dev/null &
sleep 2
if pgrep -x furnace >/dev/null; then
  echo "furnace running (log: ~/${DIR#$HOME/}/run.log)"
else
  echo "furnace exited early, log follows:" >&2; cat "$DIR/run.log" >&2; exit 1
fi
EOF
