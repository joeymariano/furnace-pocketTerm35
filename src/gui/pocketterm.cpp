/**
 * Furnace Tracker - multi-system chiptune tracker
 * Copyright (C) 2021-2026 tildearrow and contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

// Layout tweaks for small handheld screens such as the Waveshare
// PocketTerm35 (640x480). Everything here only changes behavior when
// settings.pocketTermMode is on; with it off, stock Furnace is unchanged.

#include "gui.h"

// How wide the slide-out mobile menu is in landscape, in pixels.
// This is also how far the pattern view slides right when the menu opens.
float FurnaceGUI::mobileMenuWidth() {
  if (settings.pocketTermMode) {
    // fill everything except the strip of play controls, so the menu's
    // buttons and labels aren't cut off on a narrow screen.
    // 0.16*canvasH matches the "Mobile Controls" width in editControls.cpp.
    const float controlsStripWidth=0.16f*canvasH;
    return canvasW-controlsStripWidth;
  }

  // stock Furnace: half the screen
  return 0.5f*canvasW;
}

// How many buttons fit in one row of the mobile menu, for both the scene
// tabs and the toolbar below them, so the two line up as one grid.
int FurnaceGUI::mobileMenuColumns() {
  if (settings.pocketTermMode) {
    return 3;
  }

  // stock Furnace: 5 scene tabs per row
  return 5;
}

// Height of the scene tabs (Pattern, Orders, Ins...) at the top of the
// mobile menu. In PocketTerm mode it follows the screen height so the
// tabs stay finger-sized at any resolution.
float FurnaceGUI::mobileMenuTabHeight() {
  if (settings.pocketTermMode) {
    const float shareOfScreenHeight=0.11f; // about 53px on a 480px screen
    return shareOfScreenHeight*canvasH;
  }

  // stock Furnace
  return 30.0f*dpiScale;
}

// Text size for the mobile menu's buttons, in pixels. 0 means "keep the
// current size", which leaves stock Furnace untouched.
// Use it as ImGui::PushFont(NULL,mobileMenuFontSize()).
float FurnaceGUI::mobileMenuFontSize() {
  if (settings.pocketTermMode) {
    // a third bigger than the pattern editor's 20px (patFontSize=20),
    // since the menu buttons have room to spare
    const float patternFontSize=20.0f;
    const float menuFontSize=patternFontSize*4.0f/3.0f; // about 27px
    return menuFontSize*dpiScale;
  }

  return 0.0f;
}

// Size for each toolbar button in the mobile menu. In PocketTerm mode
// every button gets the same size as a scene tab, laid out on the same
// grid (see toolbarSameLine). Returns (0,0) when PocketTerm mode is off,
// which tells ImGui to size the button to its label: stock behavior.
ImVec2 FurnaceGUI::toolbarButtonSize() {
  if (!settings.pocketTermMode) {
    return ImVec2(0.0f,0.0f);
  }

  const int columns=mobileMenuColumns();
  const float gap=ImGui::GetStyle().ItemSpacing.x;
  const float rowWidth=ImGui::GetContentRegionAvail().x;
  const float buttonWidth=(rowWidth-gap*(columns-1))/columns;

  return ImVec2(buttonWidth,mobileMenuTabHeight());
}

// Use between toolbar buttons instead of ImGui::SameLine().
// Stock Furnace keeps every button on one line. In PocketTerm mode the
// next button goes on the same line only if it fits; otherwise it wraps
// to a new row, so no button is ever cut off at the right edge.
void FurnaceGUI::toolbarSameLine(const ImVec2& buttonSize) {
  if (!settings.pocketTermMode) {
    ImGui::SameLine();
    return;
  }

  const float gap=ImGui::GetStyle().ItemSpacing.x;
  const float rightEdge=ImGui::GetWindowPos().x+ImGui::GetWindowContentRegionMax().x;
  const float nextButtonRight=ImGui::GetItemRectMax().x+gap+buttonSize.x;

  // the half pixel absorbs rounding so a row of exactly 4 still fits
  if (nextButtonRight<=rightEdge+0.5f) {
    ImGui::SameLine();
  }
}
