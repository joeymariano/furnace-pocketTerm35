#!/usr/bin/env bash
# set-config.sh - change Furnace settings on the PocketTerm35.
#
# usage: tools/pocketterm/set-config.sh key=value [key=value...]
#   e.g. tools/pocketterm/set-config.sh pocketTermMode=1 patFontSize=20
#
# Quits Furnace first (it rewrites its settings file on exit), sets each
# key, then starts Furnace again. New keys go just before the
# ~DIV_CONFIG_END~ line: anything after that marker makes Furnace think the
# file is corrupt.
#
# env overrides: PT_HOST (default joey@joeypocketterm35.local)

set -euo pipefail

source "$(dirname "$0")/common.sh"  # PT_HOST, quit/launch_furnace_on_pi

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

# Furnace rewrites its settings file when it quits: close it first
quit_furnace_on_pi

ssh "$PT_HOST" bash -s -- "$@" <<'EOF'
set -euo pipefail
CONFIG="$HOME/.config/furnace/furnace.cfg"

for setting in "$@"; do
  key="${setting%%=*}"
  # remove any old value, then add the new one before the end marker
  sed -i "/^${key}=/d" "$CONFIG"
  sed -i "s|^~DIV_CONFIG_END~\$|${setting}\n~DIV_CONFIG_END~|" "$CONFIG"
  echo "set $setting"
done
EOF

launch_furnace_on_pi
