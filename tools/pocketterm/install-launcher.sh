#!/usr/bin/env bash
# install-launcher.sh - put Furnace in the PocketTerm's menu and taskbar.
#
# Installs, for user joey on the Pi (nothing system-wide):
#   - the Furnace icon (from the synced source tree)
#   - a menu entry under Sound & Video, starting the dev build
#   - a quick-launch button on the top panel (wf-panel-pi)
# Safe to run again: it replaces its own files and adds the panel
# button only once. Run deploy.sh at least once first (it syncs the icon).

set -euo pipefail

source "$(dirname "$0")/common.sh"  # PT_HOST

ssh "$PT_HOST" bash -s <<'EOF'
set -euo pipefail
FURNACE="$HOME/furnace-dev/build/furnace"
ICON_SRC="$HOME/furnace-dev/src/res/icon.iconset/icon_256x256.png"
ICON_DIR="$HOME/.local/share/icons/hicolor/256x256/apps"
APPS_DIR="$HOME/.local/share/applications"
PANEL_INI="$HOME/.config/wf-panel-pi/wf-panel-pi.ini"

mkdir -p "$ICON_DIR" "$APPS_DIR"
cp "$ICON_SRC" "$ICON_DIR/furnace.png"

# Categories AudioVideo;Audio puts it in the Sound & Video menu.
# SDL_VIDEODRIVER=x11: the Pi's SDL2 needs XWayland (see CLAUDE.md).
cat > "$APPS_DIR/furnace.desktop" <<DESKTOP
[Desktop Entry]
Name=Furnace
Comment=Chiptune tracker (PocketTerm build)
Icon=furnace
Exec=env SDL_VIDEODRIVER=x11 $FURNACE %f
Terminal=false
Type=Application
MimeType=audio/x-fur
Categories=AudioVideo;Audio;
DESKTOP
echo "menu entry: Sound & Video > Furnace"

# quick-launch button: wf-panel-pi lists launchers by desktop file name
if ! grep -q '^launchers=.*\bfurnace\b' "$PANEL_INI"; then
  sed -i 's/^launchers=\(.*[^ ]\) *$/launchers=\1 furnace/' "$PANEL_INI"
fi
grep '^launchers=' "$PANEL_INI"
EOF
