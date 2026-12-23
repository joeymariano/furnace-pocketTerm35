# Furnace for PocketTerm35

Joey's fork of [Furnace](https://github.com/tildearrow/furnace), the chiptune tracker, adapted for the **Waveshare PocketTerm35** (Raspberry Pi 5 handheld, small screen). The PocketTerm will be an **offline composing device**: no internet, nothing to do but write music.

- `origin`: github.com/joeymariano/furnace-pocketTerm35
- `upstream`: github.com/tildearrow/furnace
- Based on upstream **dev260** (`DIV_VERSION` in `src/engine/engine.h`), fork point around commit `983cd3b25` (still upstream's latest as of 2026-12-20)
- `pocketterm` is pushed to `origin` (first push 2026-12-20). The `origin` URL is HTTPS with no saved login on this Mac, but SSH works: push with `git push git@github.com:joeymariano/furnace-pocketTerm35.git pocketterm`

## Device facts (ask Joey for anything still blank)

- PocketTerm screen: **640 × 480**, 3.5" IPS over HDMI, 5-point capacitive touch
- Input: **67-key QWERTY silicone keyboard** (no numpad, no mouse by default). Keyboard, brightness and volume go through an onboard RP2040
- Gamepad buttons are ordinary keyboard keys (from Joey, 2026-12-23): A/B/X/Y = the letters, D-pad = arrow keys, Start = Pause, Select = Print Screen
- Audio: built-in 8Ω 2W speaker plus 3.5mm out
- Bluetooth audio (Joey's WF-C710N headphones) works in Furnace through `pipewire-alsa` (installed 2026-12-21): the Pi's SDL2 only has an ALSA driver (no PulseAudio/PipeWire), so Furnace stays on `sdlAudioDriver=alsa` and that package routes ALSA's default device through PipeWire, following the system output. Without it, Furnace bypasses PipeWire and never reaches Bluetooth
- Power: USB-C charging, optional Li battery with UPS (charges while in use). Power button: short press turns it on, double-click turns it off
- Pi: **Raspberry Pi 5 Model B, 8 GB RAM, 4 cores** → build with `make -j4`
- SSH: **`joey@joeypocketterm35.local`** (key auth works)
- OS: **Debian 13 (trixie)** Raspberry Pi OS, kernel `6.18.x-rpt-rpi-2712` (correct Pi 5 image)
- Display server: **Wayland / labwc**. An earlier setup found the Pi's SDL2 didn't work with Wayland directly, so Furnace runs through XWayland: launch from SSH with `SDL_VIDEODRIVER=x11 DISPLAY=:0 XDG_RUNTIME_DIR=/run/user/1000`
- Stock Furnace (distro package) and old downloaded builds were removed on 2026-12-20. The only Furnace is the dev build in `~/furnace-dev/build/furnace`
- Furnace settings: `~/.config/furnace/furnace.cfg` (plain `key=value`; `mobileUI=true/false` toggles the touch layout). To edit it by hand: quit Furnace first and wait for it to exit (it rewrites the file on quit), and put new keys **before** the `~DIV_CONFIG_END~` line. A key after that marker makes Furnace treat the file as corrupt and silently load a backup instead
- `/boot/firmware/config.txt` loads both `waveshare-35dpi-4b` and `waveshare-35dpi-5b` overlays (vendor setup). Leave as is unless debugging the display
- Disk: ~18 GB free on the SD card
- Build tools present: cmake, g++, git, rsync, pkg-config, SDL2/fmt/freetype/zlib/ALSA dev. ccache, PulseAudio and JACK dev were installed on 2026-12-20

## The problem

- Furnace runs on the PocketTerm, but the interface feels **crammed** on the small screen.
- The worst parts are the **play/edit control buttons** and the **instrument editor**.
- Joey writes mostly for the Sega Genesis/Mega Drive (YM2612 + SN76489), so the **FM instrument editor** matters most. Other chips' editors can wait.

## Design goal: comfy, space-filling UI

The aim is for the UI to feel **comfy**: use the whole screen, with big, easy-to-hit controls and readable text, and no wasted empty space next to cramped controls.

- **Fill the available space.** Controls stretch to the edges of their area, not sit at their minimum size with empty space beside them.
- **Responsive over hard-coded.** Sizes come from the screen or the area they're in (e.g. a share of `canvasH`, or the available width split evenly), not fixed pixel counts. Named constants for the shares.
- **Nothing cut off.** Rows that don't fit wrap to a new line instead of running off the right edge.
- **Minimum tap size = a nav button.** No button may be smaller than a button in the left play strip (`mobileControlsButtonSize`, about 62×58px on the device): that's about the size of a finger. ImGui's own tiny controls (tab bar scroll arrows, combo arrows, `-`/`+` steppers) count too.
- **Consistent grid.** Related buttons share one size and line up: every toolbar (instrument/wave/sample lists, Orders, Song's file buttons) is 4 per row (`mobileMenuColumns`); the `>` menu's scene buttons are 3 per row and share the whole menu height (`mobileMenuSceneColumns`, `mobileMenuSceneTabHeight`).
- **The `>` menu is only buttons:** no lists or other information in it. Each list sits on top of its own screen (instruments on Ins, waves on Wave, samples on Sample): big toolbar, then every item underneath, the list as tall as its items, the editor below, the whole screen scrolls. Every scene tab closes the menu.
- **Scene button order** (PocketTerm, `pocketTermSceneButtons` in `pocketterm.cpp`): Song, Channels, Chips / Orders, Pattern, Ins / Sample, Wave, Mixer / Other.
- **Text size:** pattern editor 26px (`patFontSize=26`, a device setting); mobile menu buttons 26px (in `pocketterm.cpp`). Furnace's ImGui (1.92) renders any font size crisply via `ImGui::PushFont(NULL,size)`.
- Furnace's global "UI scaling" setting did **not** give a good result on the device; prefer targeted, responsive layout changes.

## Status (where we left off, 2026-12-20)

**Done in PocketTerm mode** (all on branch `pocketterm`, built and running on the device):
- Mobile menu: only the scene buttons (Joey's order), 3 per row, 26px text, filling the whole menu; every scene tab closes the menu.
- FM operators (OPN/OPM, `insTabFMPocketTermOperator` at the end of `insTabFM.cpp`): Operator on/off, then Multi | Detune, A/D/S/D2/R (finger-wide) beside the envelope drawing, TL full width, RS | AM, SSG-EG last. No swap arrows (operators, channels): a touch drag scrolls. Built 2026-12-21, Joey to check.
- Instrument, wave and sample lists on top of their own screens, with 4-per-row toolbars and rows as tall as the toolbar buttons (built 2026-12-21, Joey to check).
- Left play strip fills the screen height. Pencil buttons fly out into a 3x3 grid of circles.
- Screens at 26px with big controls: Instrument (FM operators in two rows), Orders (big buttons on top; typed numbers move right, then to the next row), Sample (tool groups and Info/Rate/Loop tabs, roomy waveform, own Select row), Song and Other (own screens instead of inside the menu), Channels, Chips, Mixer (wider sliders).
- Empty "Open or Create New" screens and the Create New chip list: double-size text, list opens under its button.
- Octave badge: shows the new octave for a second when it changes.
- PocketTerm build defaults: PocketTerm mode, mobile UI, full screen, 26px pattern font, Dracula colors.
- Tools: `deploy.sh` (sync, build, relaunch), `set-config.sh` (edit settings, relaunch), `install-launcher.sh` (menu entry under Sound & Video and a taskbar button, installed).

**Device-only settings** (in the Pi's `furnace.cfg`, not in git yet; set with `set-config.sh`):
- `<` / `>` (Shift + `,` / `.`) = octave down / up, numpad keys kept: `keybind_GUI_ACTION_OCTAVE_DOWN=536870956,1073741908`, `keybind_GUI_ACTION_OCTAVE_UP=536870958,1073741909`
- Del and Backspace only clear a note; Shift+Backspace is pull delete: `keybind_GUI_ACTION_PAT_DELETE=127,8`, `keybind_GUI_ACTION_PAT_PULL_DELETE=536870920`
- Also: `fmLayout=5` (alternate 1x4), `effectListOpen=0`, `oscOpen=0`, `volMeterOpen=0`

**Next time, start here:**
0. **Built on the device, committed and pushed 2026-12-22** (Joey: "looking pretty good and functional"):
   - Wave screen: the waveform is 70% of the screen tall (40% with the generator open) so it can be drawn on with a finger; the wave number gets half the header row, the open/save/convert buttons share the other half. Instrument and sample pickers ("01 ▼") wide enough for their number (`itemPickerWidth`).
   - Section gaps (`sectionGap`/`sectionBreak` in `pocketterm.cpp`): the space between the play strip and the screen (2× window padding) below each list, between FM operators (no table lines), and instead of divider lines (Song, Other, Sample, Chips, list toolbars).
   - Other screen's tool windows (`drawPocketTermToolWindows`): each fills the screen beside the play strip at 26px under a finger-sized "✕ Close" bar, one at a time. Settings and CV keep their own layout.
   - Sample map: 70% of the screen tall, finger-sized rows, no lines.
   - Cut-off controls: Song > Speed (boxes stacked), Sample's Zoom, Mixer names, Patchbay, Chips arrow, Pattern Manager, Presets, Backups and more. Finger-sized `-`/`+` take about 132px of a number box, so stock widths leave no room for the number.
   - Table headings (`beginTitleRow`; `reserveTitleBar`/`drawTitleBar` for tables with their own scroll bar): rounded, padded bar, no outline around the table; the scroll bar starts below it. Use these for any new table.
   - Typing a slider value: Ctrl+click (stock ImGui) works on the device, Joey wants nothing changed there.
   - Not seen on the device yet: headings in New Song, Find, wave generator FM, Command Stream Player, Debug, Settings and chip/instrument tables; a preset with chips in it.
   - Known, not fixed: closing Presets with the Close bar doesn't save its edits (Save and Close does); Sample > Loop's checkbox can't be seen until ticked (same gray as the heading); the sample map opens at the lowest octave, where `c_5` (octave -5) is easily mistaken for `C-5`.
1. **Built and on the device, pushed (2026-12-21):**
   - Committed earlier, still to check on the device: hidden "dev260" watermark; Wave screen (26px, header on rows, generator under the waveform). Reliable taps were tested by Joey (tabs work on the first tap); tooltips are hidden and a tap may wobble 12px before it scrolls.
   - FM editor: algorithm picture on its own row at the top (15% of the screen height), sliders below; a slider label that doesn't fit beside its slider goes above it (`fitSliderLabel`, used by every `CWSliderScalar`).
   - Theme: more contrast, every color from the Dracula table (basic colors off in PocketTerm builds): gray controls, purple for selected/on, pink and green grabs.
   - Tabs keep their full labels and the tab bar scrolls (`TabMinWidthShrink`).
   - No outlines anywhere in PocketTerm mode (buttons, pencil circles, windows, pop-ups, panels). Furnace's "frame borders" setting does nothing in PocketTerm mode. Table grid lines stay.
   - Chips "+" reveals the chip list inside the Chips window, under the button (no pop-up). The change-chip (eject) pop-up is still a pop-up, sized to fit beside the play strip.
   - Warning and error dialogs (e.g. Alt+F4 "save before quitting?"): 90% of the screen wide, 26px, buttons split the row. **Tested by Joey: works.** The "Erase" (clear song) dialog still has small buttons.
   - Pi desktop (not in git, in `~/.config/labwc/rc.xml`, backup `rc.xml.before-firefox`): Firefox and Audacity (installed 2026-12-21) open in full screen via labwc window rules; F11 leaves Firefox's, Audacity quits with File → Exit. Reload labwc with `kill -HUP $(pidof labwc)`.
2. Joey to check on the device: octave badge, Del behavior, Song and Other screens, Dracula colors (the mute/solo icons in the pattern header are still faint: brighten them?).
3. Check stock Furnace with PocketTerm mode **off** (not done this round).
4. Version the device config: copy `furnace.cfg` (at least the key bindings above) into `tools/pocketterm/`, with a restore step.
5. Open ideas: Patchbay tab options may be cut off at 26px; Other screen is 3 per row (labels too long for 4), could shrink only long labels instead.

## Later (parked work)

- **Start key → Play/Stop toggle** (still pending, no code needed): Start sends Pause. To bind it and keep Enter: `set-config.sh keybind_GUI_ACTION_PLAY_TOGGLE=13,1073741896` (Enter, Pause). Check the device's current value first, and remind Joey to save the song.
- **LSDJ-style note entry with the gamepad** (idea on hold, easy to medium): A places, A + D-pad changes, B + A cuts, Start plays, Select + Start switches it on and off. Design, controls and what to test first: `tools/pocketterm/lsdj-entry.md`.

## Long-term

- Long-term wish: a **GENMDDJ**-style interface (one screen, split into pages, driven by buttons). That is Phase 3, not the first job.

## Ground rules

- **Every change goes behind a setting** (e.g. "PocketTerm mode") that is **off by default**. With it off, stock Furnace must behave exactly as before.
- **Keep the diff small and isolated** so upstream merges stay painless. Add code rather than rewriting existing code. Prefer new files or clearly fenced blocks.
- **Always write human-readable code**: clear names, simple control flow, short comments explaining *why*. Readable beats clever or terse, in C++ and scripts alike. Follow best practices, especially **DRY** (no copy-paste; factor out shared code) and **KISS** (simplest thing that works).
- Furnace uses **Dear ImGui**. Work with its layout system, don't fight it.
- Reuse the existing mobile/touch code paths where they fit (`mobileUI` flag in `src/gui/gui.h`, used mostly in `gui.cpp`, `pattern.cpp`, `piano.cpp`, `settings.cpp`, `dataList.cpp`).
- Furnace is GPL. Keep license headers intact; new files get the same header.
- **Before moving on to the next area, show Joey a screenshot or describe the change.** She judges it on the real device.

## Dev practices

- **Branches:** `master` mirrors upstream Furnace untouched. All PocketTerm work goes on the **`pocketterm`** branch. `git diff master pocketterm` should always show exactly our changes. To update: merge upstream into `master`, then `master` into `pocketterm`.
- **Small commits, one logical change each** (e.g. "Add PocketTerm mode setting", then "Enlarge play/edit buttons in PocketTerm mode"), so a bad change can be found and reverted alone.
- **Isolate our code:** put most of it in our own files (e.g. `src/gui/pocketterm.cpp`). Upstream files get only a short hook like `if (pocketTermMode) ...`.
- **Named constants, not magic numbers:** e.g. `pocketTermButtonHeight` defined once, used everywhere.
- **Check every change both ways:** with PocketTerm mode **off**, stock Furnace looks and behaves the same; with it **on**, check it on the device.
- **Comment the why:** e.g. `// 640px wide: 4 operators side by side don't fit`.
- **Version the device config:** once Phase 0 settles, keep `furnace.cfg` and the exported workspace `.ini` in `tools/pocketterm/` so the setup can be restored onto a fresh SD card.
- **Back up songs from day one**, not just at Phase 2.

## Where things live

- Play/edit controls: `src/gui/editControls.cpp` (`FurnaceGUI::drawEditControls`), layout chosen by `settings.controlLayout`
- Instrument editor: `src/gui/insEdit.cpp` is only the shell. The per-chip editors are in `src/gui/insEdit/`
  - FM editor (YM2612 and other FM chips): `src/gui/insEdit/insTabFM.cpp`, layout chosen by `settings.fmLayout`
  - Macro editor: `src/gui/insEdit/insMacroEdit.cpp`, layout chosen by `settings.macroLayout`
- Settings struct and defaults: `src/gui/gui.h` (search `controlLayout`). Settings UI: `src/gui/settings.cpp`
- Bundled third-party code lives in `extern/`. Don't modify it for this project.

## Phases

### Phase 0: check what the built-in settings already fix (no code changes)

Joey tries these on the device (names may differ slightly):

- Appearance: turn off automatic UI scaling, then set **UI scaling factor**, **icon size** and **font size** by hand
- **Play/edit controls layout**: Classic / Compact / Compact (vertical) / Split
- **FM parameter editor layout**: compact 1x4 / 4x1 and the "alternate" variants
- **Macro editor layout**: try **Mobile**
- Arrange and dock windows, then **export the workspace layout** to a `.ini`

Whatever is still crammed afterwards becomes the Phase 1 scope. Record it here.

**Still crammed after Phase 0:** Phase 0 was skipped in practice: we went straight to targeted fixes (see Status above).

### Phase 1: targeted fixes (about a weekend)

1. Play/edit buttons: bigger hit targets, a layout that fits the PocketTerm's width.
2. FM instrument editor (YM2612): a compact layout that fits without endless scrolling.
3. Anything else left from the Phase 0 list.

### Phase 2: offline lockdown (only when Joey says development is done)

- Disable radios at boot in `/boot/firmware/config.txt`:
  ```
  dtoverlay=disable-wifi
  dtoverlay=disable-bt
  ```
  **Confirm with Joey first**: this cuts off SSH over Wi-Fi. Removing the lines brings the radios back.
- Boot straight into Furnace via an autostart entry (method depends on labwc vs X11).
- Songs move by USB stick. Point Furnace's default save folder somewhere sensible for that.
- Make sure the final build and all its dependencies live on the Pi so it never needs to go online again.

### Phase 3 (later, optional): GENMDDJ-style interface

A page-based, button-driven single-screen mode. This is a redesign, not a tweak (weeks of part-time work). Only start it after Joey has lived with Phase 1 and still wants it.

## Dev workflow

Code is edited on Joey's main computer (where Claude Code runs). The Pi builds and runs Furnace so changes are seen on the real screen.

- Clone with submodules: `git clone --recursive <fork-url>`
- Deploy script (to write): `tools/pocketterm/deploy.sh`
  1. `rsync` the source tree to the Pi over SSH, excluding build output and `.git`
  2. Build on the Pi with CMake + `ccache`, `make -j4` (`-j2` if RAM < 4 GB or the build runs out of memory)
  3. Kill any running Furnace, then launch the new build **on the Pi's own display**, not the SSH session: `DISPLAY=:0` for X11, or `WAYLAND_DISPLAY` + `XDG_RUNTIME_DIR` for Wayland
- **PocketTerm build option:** `cmake -DPOCKETTERM=ON` (deploy.sh sets it) makes a fresh install start with PocketTerm mode, mobile UI, full screen, a 26px pattern font and the Dracula color theme (table in `pocketterm.cpp`, `defaultGUIColor`). The defaults live together in `src/gui/gui.h` (search `GUI_POCKETTERM_MODE_DEFAULT`). They only apply when `furnace.cfg` has no value, so to test them, move `furnace.cfg` aside. Stock builds are unaffected.
- Change Furnace settings on the Pi with `tools/pocketterm/set-config.sh key=value ...` (quits Furnace, edits `furnace.cfg` safely, relaunches it). Key bindings are settings too: `keybind_GUI_ACTION_<NAME>=code,code` (key code plus modifier bits from `FURKMOD_*` in `gui.h`).
- Avoid touching `src/gui/gui.h` often: it makes almost every GUI file recompile (minutes). Edits to one `.cpp` rebuild in seconds. Batch new declarations.
- The first Pi build is slow (many emulation cores). After that, `ccache` limits rebuilds to changed files. `insTabFM.cpp` is large, so expect it to be the slowest.
- Quick layout checks can run locally with the window sized to the PocketTerm resolution. The real device has the final say.

## Known device quirks (may already be fixed; check with Joey)

- 3.5mm jack audio was coming out of one side only at one point.
- USB enumeration error (`error -110`) involving the RP2040 microcontroller.
- **Power:** on 2026-12-20 `vcgencmd get_throttled` showed `0x50000` (under-voltage and throttling had occurred since boot; the "right now" bits were clear and `vcgencmd pmic_read_adc EXT5V_V` read 5.13V). Supply is a Raspberry Pi-rated 5.1V 5A; Joey thinks the plug got jostled. The flags only clear on reboot. Check `vcgencmd get_throttled` (0x0 = clean) if builds or playback seem slow or glitchy.
- Pi 4 and Pi 5 OS images got mixed up once. Make sure the Pi is running a Pi 5 image.
