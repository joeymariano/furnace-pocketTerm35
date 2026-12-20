#!/usr/bin/env bash
# set-config.sh - change Furnace settings on the PocketTerm35.
#
# usage: tools/pocketterm/set-config.sh key=value [key=value...]
#   e.g. tools/pocketterm/set-config.sh pocketTermMode=1 patFontSize=20
#
# Quits Furnace first (it rewrites its settings file on exit), then sets
# each key. New keys go just before the ~DIV_CONFIG_END~ line: anything
# after that marker makes Furnace think the file is corrupt.
# Does not restart Furnace; run deploy.sh for that.
#
# env overrides: PT_HOST (default joey@joeypocketterm35.local)

set -euo pipefail

PT_HOST="${PT_HOST:-joey@joeypocketterm35.local}"

if [ $# -eq 0 ]; then
  sed -n '2,11p' "$0"
  exit 1
fi

for setting in "$@"; do
  case "$setting" in
    *=*) ;;
    *) echo "not key=value: $setting" >&2; exit 1 ;;
  esac
done

ssh "$PT_HOST" bash -s -- "$@" <<'EOF'
set -euo pipefail
CONFIG="$HOME/.config/furnace/furnace.cfg"

# quit Furnace and wait, so it can't overwrite our changes on exit
pkill -x furnace 2>/dev/null || true
while pgrep -x furnace >/dev/null; do sleep 0.5; done

for setting in "$@"; do
  key="${setting%%=*}"
  # remove any old value, then add the new one before the end marker
  sed -i "/^${key}=/d" "$CONFIG"
  sed -i "s|^~DIV_CONFIG_END~\$|${setting}\n~DIV_CONFIG_END~|" "$CONFIG"
  echo "set $setting"
done
EOF
