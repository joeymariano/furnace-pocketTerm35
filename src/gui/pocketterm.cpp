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

// Width of the strip of play controls on the left (landscape).
// Matches the "Mobile Controls" window size in editControls.cpp.
static float controlsStripWidth(float canvasH) {
  return 0.16f*canvasH;
}

// How wide the slide-out mobile menu is in landscape, in pixels.
// This is also how far the pattern view slides right when the menu opens.
float FurnaceGUI::mobileMenuWidth() {
  if (settings.pocketTermMode) {
    // fill everything except the strip of play controls, so the menu's
    // buttons and labels aren't cut off on a narrow screen.
    return canvasW-controlsStripWidth(canvasH);
  }

  // stock Furnace: half the screen
  return 0.5f*canvasW;
}

// How many buttons fit in one row of the mobile menu, for both the scene
// tabs and the toolbar below them, so the two line up as one grid.
int FurnaceGUI::mobileMenuColumns() {
  if (settings.pocketTermMode) {
    return 4;
  }

  // stock Furnace: 5 scene tabs per row
  return 5;
}

// Height of the scene tabs (Pattern, Orders, Ins...) at the top of the
// mobile menu. In PocketTerm mode it follows the screen height so the
// tabs stay finger-sized at any resolution.
float FurnaceGUI::mobileMenuTabHeight() {
  if (settings.pocketTermMode) {
    const float shareOfScreenHeight=0.1f; // about 48px on a 480px screen
    return shareOfScreenHeight*canvasH;
  }

  // stock Furnace
  return 30.0f*dpiScale;
}

// Text size for PocketTerm screens (mobile menu, instrument editor), in
// pixels. 0 means "keep the current size", which leaves stock Furnace
// untouched. Use it as ImGui::PushFont(NULL,pocketTermFontSize()).
float FurnaceGUI::pocketTermFontSize() {
  if (settings.pocketTermMode) {
    // big enough to read at arm's length on a 3.5" screen, while
    // "Channels" still fits a 4-per-row button with room to spare
    const float fontSize=26.0f;
    return fontSize*dpiScale;
  }

  return 0.0f;
}

// Width of each of "itemCount" items placed side by side so that together
// with the gaps between them they fill the rest of the current row.
float FurnaceGUI::rowItemWidth(int itemCount) {
  if (itemCount<1) itemCount=1;
  const float gap=ImGui::GetStyle().ItemSpacing.x;
  const float rowWidth=ImGui::GetContentRegionAvail().x;
  return (rowWidth-gap*(itemCount-1))/itemCount;
}

// Size for each toolbar button in the mobile menu. In PocketTerm mode
// every button gets the same size as a scene tab, laid out on the same
// grid (see toolbarSameLine). Returns (0,0) when PocketTerm mode is off,
// which tells ImGui to size the button to its label: stock behavior.
ImVec2 FurnaceGUI::toolbarButtonSize() {
  if (!settings.pocketTermMode) {
    return ImVec2(0.0f,0.0f);
  }

  return ImVec2(rowItemWidth(mobileMenuColumns()),mobileMenuTabHeight());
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

// Called when a scene tab (Pattern, Orders, Ins...) in the mobile menu is
// tapped. In PocketTerm mode the menu then slides shut so the chosen
// screen is visible right away.
// Every scene has a screen of its own (Song and Other get theirs in
// PocketTerm mode: drawSongScene, drawOtherScene), so the menu always closes.
void FurnaceGUI::selectMobileScene(FurnaceGUIMobileScenes scene) {
  mobScene=scene;

  if (!settings.pocketTermMode) return;
  mobileMenuOpen=false;
}

// --- floating pencil (mobile edit) buttons ---------------------------------
//
// Stock Furnace fans the 8 edit buttons out in a ring around the pencil.
// In PocketTerm mode they fly out into a 3x3 grid instead, covering the
// middle 3/4 of the screen to the right of the play controls strip, with
// the pencil in the middle cell. Every button is a circle
// as big as its cell allows, and no button can end up past the screen
// edge:
//
//   0 1 2
//   3 4 5    (4 = pencil)
//   6 7 8

const int mobileEditGridSide=3;
const float mobileEditGridShareOfScreen=0.75f; // grid width and height vs. the screen's

// Text size for the edit buttons' labels. 0 means "keep the current size".
float FurnaceGUI::mobileEditFontSize() {
  if (settings.pocketTermMode) {
    const float labelGrowth=1.75f; // labels about 3/4 bigger than normal text
    return settings.mainFontSize*labelGrowth*dpiScale;
  }

  return 0.0f;
}

// Text size for one edit button's label, shrunk only if the label at
// mobileEditFontSize() would not fit inside its circle with some padding
// (e.g. "interpolate"). 0 means "keep the current size".
float FurnaceGUI::mobileEditLabelFontSize(const char* label, const ImVec2& buttonSize) {
  if (!settings.pocketTermMode) return 0.0f;

  // the label's box fits the circle when its corners are inside it
  const ImVec2 textSize=ImGui::CalcTextSize(label);
  const float halfDiagonal=sqrtf(textSize.x*textSize.x+textSize.y*textSize.y)*0.5f;
  const float padding=0.85f; // keep the text off the circle's edge
  const float roomInCircle=buttonSize.x*0.5f*padding;

  if (halfDiagonal<=roomInCircle) return 0.0f;
  return ImGui::GetFontSize()*roomInCircle/halfDiagonal;
}

// Grid cell (0-8) for edit button 0-7: fill the cells around the pencil.
int FurnaceGUI::mobileEditGridCell(int buttonIndex) {
  if (buttonIndex<mobileEditPencilCell) return buttonIndex;
  return buttonIndex+1;
}

// Moves a button toward its grid cell. "anim" runs from 0 (still at the
// pencil) to 1 (in its cell). Leaves pos/size untouched outside
// PocketTerm mode, so the stock ring layout is used.
void FurnaceGUI::mobileEditGridPlace(int cell, float anim, ImVec2& pos, ImVec2& size) {
  if (!settings.pocketTermMode) return;

  // the grid area: 3/4 of the space right of the play controls strip,
  // centered in that space, so the strip stays visible
  const float stripWidth=controlsStripWidth(canvasH);
  const ImVec2 space(canvasW-stripWidth,canvasH);
  const ImVec2 gridSize(space.x*mobileEditGridShareOfScreen,space.y*mobileEditGridShareOfScreen);
  const ImVec2 gridOrigin(
    stripWidth+(space.x-gridSize.x)*0.5f,
    (space.y-gridSize.y)*0.5f
  );

  // cell size: the grid area split into 3x3, with a gap between cells
  const float gap=ImGui::GetStyle().ItemSpacing.x;
  const ImVec2 cellSize(
    (gridSize.x-gap*(mobileEditGridSide-1))/mobileEditGridSide,
    (gridSize.y-gap*(mobileEditGridSide-1))/mobileEditGridSide
  );

  const int column=cell%mobileEditGridSide;
  const int row=cell/mobileEditGridSide;
  ImVec2 targetPos(
    gridOrigin.x+column*(cellSize.x+gap),
    gridOrigin.y+row*(cellSize.y+gap)
  );

  // a square as big as the cell allows, centered in it: round once drawn
  const float side=MIN(cellSize.x,cellSize.y);
  targetPos.x+=(cellSize.x-side)*0.5f;
  targetPos.y+=(cellSize.y-side)*0.5f;
  const ImVec2 targetSize(side,side);

  // the stock animation curve overshoots a little before settling;
  // stop at the cell instead, so no button ever goes past the screen edge
  anim=MIN(anim,1.0f);

  // fly out from where the pencil rests
  const ImVec2 startPos(mobileEditButtonPos.x*canvasW,mobileEditButtonPos.y*canvasH);
  const ImVec2 startSize=mobileEditButtonSize;

  pos=ImVec2(
    startPos.x+(targetPos.x-startPos.x)*anim,
    startPos.y+(targetPos.y-startPos.y)*anim
  );
  size=ImVec2(
    startSize.x+(targetSize.x-startSize.x)*anim,
    startSize.y+(targetSize.y-startSize.y)*anim
  );
}

// Size of each button in the play controls strip on the left (the menu
// button plus play, stop, step, repeat, edit, metronome). Stock: squares
// as wide as the strip, which leaves a gap at the bottom of a short
// screen. PocketTerm mode (landscape): buttons stretch taller so the
// whole strip is filled, top to bottom.
ImVec2 FurnaceGUI::mobileControlsButtonSize(float stripWidth) {
  const ImVec2 square(stripWidth,stripWidth);
  if (!settings.pocketTermMode || portrait) return square;

  // 7 buttons plus the separator under the menu button: 8 items, so 7
  // gaps between them, and the separator line itself is 1px tall
  const int buttonCount=7;
  const int gapCount=7;
  const float separatorHeight=1.0f;

  const float gap=ImGui::GetStyle().ItemSpacing.y;
  const float stripHeight=ImGui::GetContentRegionAvail().y;
  const float buttonHeight=(stripHeight-gap*gapCount-separatorHeight)/buttonCount;

  return ImVec2(stripWidth,buttonHeight);
}

// Big text: twice the normal size in PocketTerm mode, for prompts that
// should be easy to read and tap, such as the "no instrument selected -
// Open or Create New" screens and the instrument type list that "Create
// New" pops up. Wrap the content in pushBigTextFont()/popBigTextFont().
// Stock Furnace keeps its usual size.
void FurnaceGUI::pushBigTextFont() {
  float fontSize=0.0f; // 0 means "keep the current size"
  if (settings.pocketTermMode) {
    const float growth=2.0f;
    fontSize=settings.mainFontSize*growth*dpiScale;
  }
  ImGui::PushFont(NULL,fontSize);
}

void FurnaceGUI::popBigTextFont() {
  ImGui::PopFont();
}

// --- pop-ups opened from a button --------------------------------------
//
// Stock Furnace opens some pop-ups (like the instrument type list) wherever
// the mouse is. On a touch screen that lands them under your finger, off
// to one side. In PocketTerm mode they open centered just below the button
// that was tapped instead.

// Call right after the button that opens the pop-up was pressed.
void FurnaceGUI::rememberPopupAnchor() {
  popupAnchorMin=ImGui::GetItemRectMin();
  popupAnchorMax=ImGui::GetItemRectMax();
}

// Call right before ImGui::BeginPopup().
void FurnaceGUI::placeNextPopupUnderAnchor() {
  if (!settings.pocketTermMode) return;

  // nothing remembered yet (e.g. opened with a keyboard shortcut):
  // let Furnace place it as usual
  const bool haveAnchor=(popupAnchorMax.x>0.0f || popupAnchorMax.y>0.0f);
  if (!haveAnchor) return;

  const float gap=ImGui::GetStyle().ItemSpacing.y;
  const ImVec2 belowButtonCenter(
    (popupAnchorMin.x+popupAnchorMax.x)*0.5f,
    popupAnchorMax.y+gap
  );
  // pivot (0.5,0): the pop-up's top center sits at that point
  ImGui::SetNextWindowPos(belowButtonCenter,ImGuiCond_Always,ImVec2(0.5f,0.0f));
}

// --- sample editor ------------------------------------------------------
//
// In PocketTerm mode the sample editor's 28 tool buttons are split into
// groups (Edit, Process, Effects, Loop, Play) with one row of group tabs,
// and the Info/Rate/Loop panel shows one section at a time as tabs. Both
// leave the waveform as much room as possible. Stock Furnace shows
// everything at once, as before.

const char* sampleToolGroupNames[SAMPLE_TOOL_GROUP_COUNT]={
  _N("Edit"), _N("Process"), _N("Effects"), _N("Loop"), _N("Play")
};

const char* sampleInfoTabNames[SAMPLE_INFO_TAB_COUNT]={
  _N("Info"), _N("Rate"), _N("Loop"), _N("Chips")
};

// A row of equal-width tab buttons filling the row; the selected one is
// lit. Returns the index of the tab tapped this frame, or -1.
int FurnaceGUI::pocketTermTabRow(const char* const* names, int count, int selected) {
  int tapped=-1;
  const ImVec2 buttonSize(rowItemWidth(count),0.0f);
  // each tab row gets its own ID scope, so two rows can both have a "Loop"
  // tab (sample info and sample tools) without their buttons clashing
  ImGui::PushID(names);
  for (int i=0; i<count; i++) {
    if (i>0) ImGui::SameLine();
    pushToggleColors(i==selected);
    if (ImGui::Button(_(names[i]),buttonSize)) tapped=i;
    popToggleColors();
  }
  ImGui::PopID();
  return tapped;
}

void FurnaceGUI::drawSampleToolGroupTabs() {
  if (!settings.pocketTermMode) return;
  const int tapped=pocketTermTabRow(sampleToolGroupNames,SAMPLE_TOOL_GROUP_COUNT,sampleToolGroup);
  if (tapped>=0) sampleToolGroup=tapped;
}

// Wrap each group of tool buttons in begin/endSampleToolGroup(). Buttons
// of groups that aren't selected are skipped, the same way ImGui skips
// the contents of a collapsed window.
void FurnaceGUI::beginSampleToolGroup(int group) {
  ImGuiWindow* window=ImGui::GetCurrentWindow();
  sampleToolGroupWasSkipping=window->SkipItems;
  if (settings.pocketTermMode && group!=sampleToolGroup) {
    window->SkipItems=true;
    // skipped buttons don't become the "last item", so hover/click checks
    // after them (tooltips, long-press, right-click) would otherwise react
    // to whatever was drawn before the group: make those checks fail
    ImGui::GetCurrentContext()->LastItemData.StatusFlags=ImGuiItemStatusFlags_None;
  }
}

void FurnaceGUI::endSampleToolGroup() {
  ImGui::GetCurrentWindow()->SkipItems=sampleToolGroupWasSkipping;
}

// Tabs above the Info/Rate/Loop panel. Tapping the open tab again folds
// the panel away (same as the panel's own collapse button).
void FurnaceGUI::drawSampleInfoTabs(bool hasChipsTab) {
  if (!settings.pocketTermMode) return;
  const int tabCount=hasChipsTab?SAMPLE_INFO_TAB_COUNT:SAMPLE_INFO_TAB_COUNT-1;
  if (sampleInfoTab>=tabCount) sampleInfoTab=0;

  const int tapped=pocketTermTabRow(sampleInfoTabNames,tabCount,sampleInfo?sampleInfoTab:-1);
  if (tapped<0) return;
  if (tapped==sampleInfoTab && sampleInfo) {
    sampleInfo=false;
  } else {
    sampleInfoTab=tapped;
    sampleInfo=true;
  }
}

// Extra table flags for the Info/Rate/Loop panel: in PocketTerm mode its
// columns can be hidden, and that hiding isn't saved to the layout file.
int FurnaceGUI::sampleInfoTableFlags() {
  if (!settings.pocketTermMode) return 0;
  return ImGuiTableFlags_Hideable|ImGuiTableFlags_NoSavedSettings;
}

// Call right after BeginTable() of the Info/Rate/Loop panel: in PocketTerm
// mode only the selected tab's column is shown.
void FurnaceGUI::showOnlySampleInfoTab(int columnCount) {
  if (!settings.pocketTermMode) return;
  for (int i=0; i<columnCount; i++) {
    ImGui::TableSetColumnEnabled(i,i==sampleInfoTab);
  }
}

// The waveform normally gets whatever height is left at the bottom of the
// window. With big text and an open Info/Rate/Loop tab nothing is left on
// a 480px screen, so in PocketTerm mode it gets at least a share of the
// screen height; the editor window scrolls if the total doesn't fit.
static const float sampleViewMinShareOfScreen=0.4f;

float FurnaceGUI::sampleViewHeight(float leftoverHeight) {
  if (!settings.pocketTermMode) return leftoverHeight;
  // the selection inputs get their own row under the waveform: leave room
  const float selectionRow=ImGui::GetFrameHeightWithSpacing();
  return MAX(leftoverHeight-selectionRow,sampleViewMinShareOfScreen*canvasH);
}

// --- Song screen ----------------------------------------------------------

// Position and size of a mobile scene window: right of the play strip
// (below it in portrait), sliding along as the menu opens. Same numbers as
// the stock scene windows (e.g. drawSampleEdit).
void FurnaceGUI::placeMobileSceneWindow() {
  const float stripSize=portrait?0.16f*canvasW:controlsStripWidth(canvasH);
  const float pianoSize=pianoOpen?(portrait?0.4f*canvasW:0.3f*canvasH):0.0f;
  if (portrait) {
    patWindowPos=ImVec2(0.0f,mobileMenuPos*-0.65f*canvasH);
    patWindowSize=ImVec2(canvasW,canvasH-stripSize-pianoSize);
  } else {
    patWindowPos=ImVec2(stripSize+mobileMenuWidth()*mobileMenuPos,0.0f);
    patWindowSize=ImVec2(canvasW-stripSize,canvasH-pianoSize);
  }
  ImGui::SetNextWindowPos(patWindowPos);
  ImGui::SetNextWindowSize(patWindowSize);
}

// Song and Other live inside the menu in stock mobile UI. In PocketTerm
// mode they open as screens to the right, like Sample. Both use this
// window: placed like the other scenes, 26px text. Always pair
// begin/endMenuSceneWindow; draw the content only if begin returns true,
// and hand that result to end.
bool FurnaceGUI::beginMenuSceneWindow(const char* name) {
  placeMobileSceneWindow();
  const bool visible=ImGui::Begin(name,NULL,globalWinFlags,_(name));
  if (visible) ImGui::PushFont(NULL,pocketTermFontSize());
  return visible;
}

void FurnaceGUI::endMenuSceneWindow(bool visible) {
  if (visible) ImGui::PopFont(); // begin pushed it only when visible
  ImGui::End();
}

void FurnaceGUI::drawSongScene() {
  const bool visible=beginMenuSceneWindow("Song");
  if (visible) drawMobileSongContent();
  endMenuSceneWindow(visible);
}

void FurnaceGUI::drawOtherScene() {
  const bool visible=beginMenuSceneWindow("Other");
  if (visible) drawMobileOtherContent();
  endMenuSceneWindow(visible);
}

// A fixed stock size (e.g. a mixer slider's width), grown in PocketTerm
// mode by as much as the text grows (26px vs the normal font size), so the
// control stays in proportion with its bigger label.
float FurnaceGUI::scaleWithPocketTermFont(float stockSize) {
  if (!settings.pocketTermMode) return stockSize;
  return stockSize*pocketTermFontSize()/MAIN_FONT_SIZE;
}
