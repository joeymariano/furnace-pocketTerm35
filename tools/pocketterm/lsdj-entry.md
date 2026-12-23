# LSDJ-style entry on the PocketTerm's gamepad

## Context

Joey wants to write patterns with the PocketTerm35's built-in gamepad, the way LSDJ works on a Game Boy: no typing notes, just A, B and the D-pad. Furnace's key bindings can't express "hold A and press the D-pad", so it needs a small addition. First version: pattern editing only, switched on and off with Select + Start.

**Status (2026-12-23): an idea on hold. Nothing is built.** Joey chose the scope and the on/off combo; the rest is a proposal to go over together before starting.

## What the buttons send (from Joey)

| Button | Key |
|---|---|
| A, B, X, Y | The letters A, B, X, Y |
| D-pad | Arrow keys |
| Start | Pause |
| Select | Print Screen |

What follows from that:
- **No gamepad support needed.** Furnace already receives these as normal key presses.
- **Furnace can't tell the A button from the letter A.** While the mode is on, A and B can't be typed on the Pattern screen, including as hex digits (0A, 0B). A + D-pad sets those values instead. Text boxes and all other screens still type normally.
- **Select is probably taken by the Pi's desktop**, which normally uses Print Screen for screenshots (not checked on the device). If so, that shortcut has to go for Select to reach Furnace.

## How hard

**Easy to medium**, easier than before we knew the keys. Placing, changing, deleting, undo and note preview already exist in Furnace.

- The code is small. The build takes several minutes, because it touches `gui.h`. Most of the time goes into Joey trying it and adjusting the feel.
- **One thing left to test:** that the keyboard reports A + arrow, B + A and Select + Start when held together. Some small keyboards don't.

## Controls (Pattern screen, mode on)

| Buttons | Does |
|---|---|
| D-pad | Move the cursor |
| A on an empty cell | Place the last note (with the current instrument) or last value |
| A on a filled cell | Remember it as the "last" one, and play it if it's a note |
| A + left / right | Note: down / up a semitone. Value: -1 / +1 |
| A + up / down | Note: up / down an octave. Value: +16 / -16 |
| B + A | Cut the cell, and remember it |
| Start | Play / stop |
| Select + Start | LSDJ mode on / off |

- As in LSDJ, the cursor **stays on the row** after placing a note.
- Edits go where the cursor is, even during playback, so "follow pattern" is off while the mode is on and goes back to how it was afterwards.
- X and Y are free for later. With the mode off, every key works as it does now.

## Approach

1. **Test the combos** with Joey: `evtest` over SSH while Joey holds each one. If one isn't reported, pick another together.
2. **Free up Select:** override the Print Screen shortcut in the Pi's `~/.config/labwc/rc.xml` (back it up first, then reload labwc). Give screenshots another shortcut if Joey wants to keep one.
3. **The handler, in a new file `src/gui/lsdjEntry.cpp`** (added beside `pocketterm.cpp` in `CMakeLists.txt`):
   - One named table of the keys above. It tracks which are held, and clears them when the window loses focus so nothing sticks.
   - One function decides what each press does. The D-pad repeats while held; A, B and Start don't. Start plays only if Select isn't held.
   - Reuses `moveCursor` (`cursor.cpp`), `doTranspose`, `doDelete` and `prepareUndo`/`makeUndo` (`editing.cpp`) on the single cell, `previewNote` (`gui.cpp`) while the song is stopped, and `GUI_ACTION_PLAY_TOGGLE`.
   - Placing gets its own small function: `noteInput` moves the cursor down and records at the play position, and LSDJ does neither.
4. **Short hooks:** an early check in `keyDown` and `keyUp` (`gui.cpp`), after the key-binding and file-picker checks; state and a saved setting `lsdjEntry` in `gui.h`, off by default. PocketTerm mode only, so stock Furnace doesn't change.
5. **Badge:** split the drawing out of `drawOctaveBadge` (`pocketterm.cpp`) so the octave and "LSDJ on / off" share it.

## Later, not in this version

Select + D-pad to switch screens, B + D-pad to jump channels or pages, selecting and pasting, and something for X and Y.

## Verification

1. Compile-check on the Mac, then build when Joey says "build" (save the song first).
2. On a throwaway song, simulate the keys on the device and check every row of the controls table with screenshots, including undo after each edit and samples on FM 6.
3. Mode off: typing notes and hex A/B still works. Mode on: A and B still type in text boxes such as instrument names.
4. Start and Select + Start don't trigger each other, and nothing stays stuck after switching windows.
5. Joey plays with it and judges the feel. Commit once Joey is happy.
