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
#include "guiConst.h" // guiColors: stock default colors
#include "IconsFontAwesome4.h" // tab arrows

// Width of the strip of play controls on the left (landscape).
// Matches the "Mobile Controls" window size in editControls.cpp.
static float controlsStripWidth(float canvasH) {
  return 0.16f*canvasH;
}

// Where the current screen (pattern, sample editor...) goes: everything
// right of the play strip (above it in portrait). Used to center things
// such as the pencil grid and the octave badge in the visible space.
ImRect FurnaceGUI::sceneArea() {
  if (portrait) {
    return ImRect(0.0f,0.0f,canvasW,canvasH-0.16f*canvasW);
  }
  return ImRect(controlsStripWidth(canvasH),0.0f,canvasW,canvasH);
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

// How many toolbar buttons (+, copy, open, save... in the instrument,
// wave and sample lists, Orders, Song's file buttons) go in one row.
int FurnaceGUI::mobileMenuColumns() {
  if (settings.pocketTermMode) {
    return 4;
  }

  // stock Furnace: 5 scene tabs per row
  return 5;
}

// How many scene buttons (Pattern, Orders, Ins...) go in one row of the >
// menu. Stock Furnace uses the same grid as the toolbars.
int FurnaceGUI::mobileMenuSceneColumns() {
  if (settings.pocketTermMode) {
    // fewer, wider scene buttons: the menu's main choices, easy to hit
    return 3;
  }
  return mobileMenuColumns();
}

// The smallest a control may be in PocketTerm mode: as tall as a button
// in the play strip on the left, about the size of a fingertip (~58px on
// the 480px screen). The strip's 7 buttons share the screen height, after
// the window padding, the 7 gaps between its items and the 1px separator
// under the menu button.
float FurnaceGUI::fingerSize() {
  const int buttonCount=7;
  const int gapCount=7;
  const float separatorHeight=1.0f;

  const ImGuiStyle& style=ImGui::GetStyle();
  const float stripHeight=canvasH-2.0f*style.WindowPadding.y;
  return (stripHeight-style.ItemSpacing.y*gapCount-separatorHeight)/buttonCount;
}

// PocketTerm: every ImGui control (buttons, -/+ steppers, combo arrows,
// checkboxes, tabs, sliders, input boxes) at least finger-sized. Their
// height is the text plus the frame padding above and below, so the
// padding makes up the difference. Called every frame because the screen
// size can change after the style was set up (e.g. going full screen).
void FurnaceGUI::applyFingerSizeStyle() {
  if (!settings.pocketTermMode) return;
  const float padding=MAX(0.0f,(fingerSize()-pocketTermFontSize())*0.5f);
  // same on the sides, so an icon button is about as wide as it is tall
  ImGui::GetStyle().FramePadding=ImVec2(padding,padding);
}

// Height of the big PocketTerm buttons: toolbars (see mobileMenuColumns),
// dialog buttons, the Other screen, list rows. Stock Furnace uses it for
// the scene tabs too. In PocketTerm mode: finger-sized.
float FurnaceGUI::mobileMenuTabHeight() {
  if (settings.pocketTermMode) return fingerSize();

  // stock Furnace
  return 30.0f*dpiScale;
}

// The scene buttons of the > menu in PocketTerm mode, in Joey's working
// order: song setup first, then the screens used while writing, then the
// rest. Labels are translated when drawn (drawPocketTermSceneButtons).
struct PocketTermSceneButton {
  const char* label;
  FurnaceGUIMobileScenes scene;
};
static const PocketTermSceneButton pocketTermSceneButtons[]={
  {"Song",     GUI_SCENE_SONG},
  {"Channels", GUI_SCENE_CHANNELS},
  {"Chips",    GUI_SCENE_CHIPS},
  {"Orders",   GUI_SCENE_ORDERS},
  {"Pattern",  GUI_SCENE_PATTERN},
  {"Ins",      GUI_SCENE_INSTRUMENT},
  {"Sample",   GUI_SCENE_SAMPLE},
  {"Wave",     GUI_SCENE_WAVETABLE},
  {"Mixer",    GUI_SCENE_MIXER},
  {"Other",    GUI_SCENE_OTHER},
};
static const int pocketTermSceneButtonCount=sizeof(pocketTermSceneButtons)/sizeof(pocketTermSceneButtons[0]);

// Height of the scene buttons (Pattern, Orders, Ins...) in the > menu.
// In PocketTerm mode the menu holds nothing but these buttons, so their
// rows share the whole menu height. Call it while drawing the menu: it
// measures the current window.
float FurnaceGUI::mobileMenuSceneTabHeight() {
  if (!settings.pocketTermMode) return mobileMenuTabHeight();

  const int columns=mobileMenuSceneColumns();
  const int rows=(pocketTermSceneButtonCount+columns-1)/columns; // last row may be partly empty
  const ImGuiStyle& style=ImGui::GetStyle();
  const float menuHeight=ImGui::GetWindowHeight()-2.0f*style.WindowPadding.y;
  // each table row adds cell padding above and below its button
  return menuHeight/rows-2.0f*style.CellPadding.y;
}

// Text size for PocketTerm screens (mobile menu, instrument editor), in
// pixels. 0 means "keep the current size", which leaves stock Furnace
// untouched. Use it as ImGui::PushFont(NULL,pocketTermFontSize()).
float FurnaceGUI::pocketTermFontSize() {
  if (settings.pocketTermMode) {
    // big enough to read at arm's length on a 3.5" screen, while
    // "Channels" still fits a menu button with room to spare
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
  return gridButtonSize(mobileMenuColumns());
}

// The same for a grid with another number of columns, for labels too long
// for the toolbar's 4 (e.g. "De-duplicate patterns").
ImVec2 FurnaceGUI::gridButtonSize(int columns) {
  if (!settings.pocketTermMode) return ImVec2(0.0f,0.0f);
  return ImVec2(rowItemWidth(columns),mobileMenuTabHeight());
}

// Size of a toolbar button with a long label ("Restore Backup") that takes
// several cells of the grid, and the gaps between them.
ImVec2 FurnaceGUI::spanToolbarCells(const ImVec2& buttonSize, int cells) {
  if (!settings.pocketTermMode) return buttonSize;
  const float gap=ImGui::GetStyle().ItemSpacing.x;
  return ImVec2(buttonSize.x*cells+gap*(cells-1),buttonSize.y);
}

// How big ImGui makes a button for this label. For toolbarSameLine() in
// rows of buttons that aren't on a grid.
ImVec2 FurnaceGUI::labelButtonSize(const char* label) {
  const ImVec2 padding=ImGui::GetStyle().FramePadding;
  const ImVec2 textSize=ImGui::CalcTextSize(label,NULL,true);
  return ImVec2(textSize.x+2.0f*padding.x,textSize.y+2.0f*padding.y);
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

// --- number boxes and pickers ----------------------------------------------
//
// Stock widths are for small text and thin padding. With finger-sized
// controls, the arrow of a picker or the -/+ buttons of a number box fill
// all of a stock width, and no room is left for the number itself.

// Width of the picker with the current instrument's or sample's number:
// room for the number beside the finger-sized arrow.
float FurnaceGUI::itemPickerWidth() {
  if (!settings.pocketTermMode) return 72.0f*dpiScale;
  return 2.5f*fingerSize();
}

// Width of a number box without -/+ buttons that fits its widest number.
float FurnaceGUI::numberInputWidth(float stockWidth, const char* widestNumber) {
  if (!settings.pocketTermMode) return stockWidth;
  return labelButtonSize(widestNumber).x; // a box pads its text like a button
}

// Things that sit side by side in stock but don't fit that way in
// PocketTerm mode (e.g. the two Virtual Tempo boxes) go under each other,
// each as wide as the space it's in.
float FurnaceGUI::stackedInputWidth(float stockWidth) {
  if (!settings.pocketTermMode) return stockWidth;
  return ImGui::GetContentRegionAvail().x;
}

// Use between them instead of ImGui::SameLine().
void FurnaceGUI::stackedSameLine() {
  if (!settings.pocketTermMode) ImGui::SameLine();
}

// --- instrument, wave and sample lists --------------------------------------
//
// In PocketTerm mode each list sits on top of its own screen (Ins, Wave,
// Sample) instead of in the > menu: big toolbar first, then every item
// right underneath. The list is as tall as its items and the whole screen
// scrolls, so the editor follows below it.

// Child window flags for a list: grow with the items in PocketTerm mode,
// fill the space left (stock) otherwise.
int FurnaceGUI::dataListChildFlags() {
  return settings.pocketTermMode?ImGuiChildFlags_AutoResizeY:0;
}

// Table flags for a list: stock gives the list its own scroll bar. In
// PocketTerm mode the screen scrolls instead, and the table must be told
// to fill the width: inside a child that grows with its items, ImGui
// would otherwise shrink the table to its widest item.
int FurnaceGUI::dataListTableFlags() {
  return settings.pocketTermMode?ImGuiTableFlags_SizingStretchSame:ImGuiTableFlags_ScrollY;
}

// Height of one list row (0 = as tall as its text). PocketTerm rows are as
// tall as the toolbar buttons, so each item is easy to tap.
float FurnaceGUI::dataListRowHeight(float stockHeight) {
  if (!settings.pocketTermMode) return stockHeight;
  return mobileMenuTabHeight();
}

// Call between ImGui::SameLine() and the text beside a list row's
// Selectable (the item's name). PocketTerm rows are taller than the text,
// so move it down to the middle of the row.
void FurnaceGUI::centerTextInListRow() {
  if (!settings.pocketTermMode) return;
  const float spareHeight=dataListRowHeight(0.0f)-ImGui::GetTextLineHeight();
  ImGui::SetCursorPosY(ImGui::GetCursorPosY()+spareHeight*0.5f);
}

// Called when a scene tab (Pattern, Orders, Ins...) in the mobile menu is
// tapped. In PocketTerm mode the menu then slides shut so the chosen
// screen is visible right away.
// Every scene has a screen of its own (Song and Other get theirs in
// PocketTerm mode: drawMenuScene), so the menu always closes.
void FurnaceGUI::selectMobileScene(FurnaceGUIMobileScenes scene) {
  mobScene=scene;

  if (!settings.pocketTermMode) return;
  mobileMenuOpen=false;
}

// Draws the scene buttons of the > menu in PocketTerm mode (order and
// labels in pocketTermSceneButtons). Called inside the "SceneSel" table
// with the first cell already open; each button after the first moves on
// to the next cell.
void FurnaceGUI::drawPocketTermSceneButtons(const ImVec2& buttonSize) {
  for (int i=0; i<pocketTermSceneButtonCount; i++) {
    if (i>0) ImGui::TableNextColumn();
    const PocketTermSceneButton& button=pocketTermSceneButtons[i];
    if (ImGui::Button(_(button.label),buttonSize)) {
      selectMobileScene(button.scene);
    }
  }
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

static const int mobileEditGridSide=3;
static const float mobileEditGridShareOfScreen=0.75f; // grid width and height vs. the screen's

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

  // the grid area: 3/4 of the space beside the play controls strip,
  // centered in that space, so the strip stays visible
  const ImRect area=sceneArea();
  const ImVec2 space=area.GetSize();
  const ImVec2 gridSize(space.x*mobileEditGridShareOfScreen,space.y*mobileEditGridShareOfScreen);
  const ImVec2 gridOrigin(
    area.Min.x+(space.x-gridSize.x)*0.5f,
    area.Min.y+(space.y-gridSize.y)*0.5f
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
  return ImVec2(stripWidth,fingerSize());
}

// Big text: twice the normal size in PocketTerm mode, for things that
// should be easy to read and tap, such as the instrument type list that
// the instrument list's "+" pops up. Wrap the content in pushBigTextFont()/popBigTextFont().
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
// to one side, or partly off the screen. In PocketTerm mode they open just
// below the button that was tapped, as wide as the screen beside the play
// strip and never taller than the space left below: a long list scrolls.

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

  const ImRect area=sceneArea();
  const float gap=ImGui::GetStyle().ItemSpacing.y;
  // a button low on the screen would leave no room below it: start no
  // lower than the middle, so the pop-up always gets half the screen
  const float top=MIN(popupAnchorMax.y+gap,area.GetCenter().y);
  const float width=area.GetWidth();
  const float maxHeight=area.Max.y-top-gap;
  ImGui::SetNextWindowPos(ImVec2(area.Min.x,top));
  ImGui::SetNextWindowSizeConstraints(ImVec2(width,0.0f),ImVec2(width,maxHeight));
}

// --- sample editor ------------------------------------------------------
//
// In PocketTerm mode the sample editor's 28 tool buttons are split into
// groups (Edit, Process, Effects, Loop, Play) with one row of group tabs,
// and the Info/Rate/Loop panel shows one section at a time as tabs. Both
// leave the waveform as much room as possible. Stock Furnace shows
// everything at once, as before.

static const char* sampleToolGroupNames[SAMPLE_TOOL_GROUP_COUNT]={
  _N("Edit"), _N("Process"), _N("Effects"), _N("Loop"), _N("Play")
};

static const char* sampleInfoTabNames[SAMPLE_INFO_TAB_COUNT]={
  _N("Info"), _N("Rate"), _N("Loop"), _N("Chips")
};

// A button that is lit while "on". Returns true when tapped.
bool FurnaceGUI::pocketTermToggleButton(const char* label, bool on, const ImVec2& size) {
  pushToggleColors(on);
  const bool tapped=ImGui::Button(label,size);
  popToggleColors();
  return tapped;
}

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
    if (pocketTermToggleButton(_(names[i]),i==selected,buttonSize)) tapped=i;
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

// Width of the Zoom box. PocketTerm: Zoom has a row of its own, and the box
// takes what the "100%"/"Auto" and "..." buttons after it leave.
float FurnaceGUI::sampleZoomInputWidth() {
  if (!settings.pocketTermMode) return 150.0f*dpiScale;

  const float resetButton=MAX(labelButtonSize("100%").x,labelButtonSize("Auto").x);
  const float menuButton=MAX(labelButtonSize(ICON_FA_ELLIPSIS_H).x,ImGui::GetFrameHeight());
  const float gaps=2.0f*ImGui::GetStyle().ItemSpacing.x;
  const float rounding=1.0f; // so the last button isn't a hair too wide and wraps
  return ImGui::GetContentRegionAvail().x-resetButton-menuButton-gaps-rounding;
}

// Stock shows up to 6 digits ("43.8141%"). PocketTerm: 3, or whole numbers
// from 1000% up, so it always fits beside the finger-sized -/+ buttons.
const char* FurnaceGUI::sampleZoomFormat(double zoomPercent) {
  if (!settings.pocketTermMode) return "%g%%";
  return (zoomPercent<999.5)?"%.3g%%":"%.0f%%";
}

// --- wavetable editor -----------------------------------------------------
//
// In PocketTerm mode the header wraps onto three rows that fill the width
// (wave number and file buttons; Steps/Lines/Generator; Width and Height),
// and the generator opens under the waveform instead of in a 250px column
// beside it.

// Steps / Lines / Generator, sharing one row. Stock Furnace has Steps and
// Lines as radio buttons and the generator behind a small arrow button.
void FurnaceGUI::drawWaveStyleRow() {
  const ImVec2 buttonSize(rowItemWidth(3),0.0f);
  if (pocketTermToggleButton(_("Steps"),waveEditStyle==0,buttonSize)) {
    waveEditStyle=0;
  }
  ImGui::SameLine();
  if (pocketTermToggleButton(_("Lines"),waveEditStyle==1,buttonSize)) {
    waveEditStyle=1;
  }
  ImGui::SameLine();
  if (pocketTermToggleButton(_("Generator"),waveGenVisible,buttonSize)) {
    waveGenVisible=!waveGenVisible;
  }
}

// Width of the wavetable's Width and Height inputs. Stock: 96px each.
// PocketTerm: the two share their row, around the "Height" label between
// them; the last one takes whatever is left.
float FurnaceGUI::waveSizeInputWidth(bool isLastInput) {
  if (!settings.pocketTermMode) return 96.0f*dpiScale;

  const float rest=ImGui::GetContentRegionAvail().x;
  if (isLastInput) return rest;
  const float gap=ImGui::GetStyle().ItemSpacing.x;
  const float heightLabel=ImGui::CalcTextSize(_("Height")).x;
  return (rest-heightLabel-2.0f*gap)*0.5f;
}

// Height of the waveform. Stock: whatever is left in the window. In
// PocketTerm mode the wave list and finger-sized header above it leave
// almost nothing, so the waveform gets a fixed share of the screen: big
// enough to draw on with a finger, and the window scrolls to reach it.
// With the generator open it's shorter, so the generator below is in view.
static const float waveViewShare=0.7f; // of canvasH
static const float waveViewShareWithGenerator=0.4f; // of canvasH

float FurnaceGUI::waveViewHeight(float leftoverHeight) {
  if (!settings.pocketTermMode) return leftoverHeight;
  return (waveGenVisible?waveViewShareWithGenerator:waveViewShare)*canvasH;
}

// The generator panel normally scrolls inside a box as tall as the
// waveform. Under the waveform (PocketTerm) it grows to fit its contents
// instead, so there is one scroll (the window's), not a box inside it.
ImGuiChildFlags FurnaceGUI::waveGenChildFlags() {
  if (!settings.pocketTermMode) return ImGuiChildFlags_None;
  return ImGuiChildFlags_AutoResizeY;
}

// --- sample map (Instrument screen, Sample tab) -----------------------------

// Height of the sample map table. Stock (0): whatever is left in the window.
// In PocketTerm mode the screen scrolls and leaves almost nothing, so the
// map gets a fixed share of the screen and scrolls inside it.
static const float sampleMapShareOfScreen=0.7f; // of canvasH

float FurnaceGUI::sampleMapHeight() {
  if (!settings.pocketTermMode) return 0.0f;
  return sampleMapShareOfScreen*canvasH-titleBarHeight();
}

// Stock draws a grid. PocketTerm has no lines; padding at the sides keeps
// the text off the edges instead.
ImGuiTableFlags FurnaceGUI::sampleMapTableFlags() {
  const ImGuiTableFlags flags=ImGuiTableFlags_ScrollY|ImGuiTableFlags_SizingStretchSame;
  return flags|(settings.pocketTermMode?ImGuiTableFlags_PadOuterX:ImGuiTableFlags_Borders);
}

// One tappable number or note in the sample map. Stock cells are only as
// big as their text; PocketTerm cells are at least finger-sized.
bool FurnaceGUI::sampleMapCell(const char* label, bool selected) {
  if (!settings.pocketTermMode) return ImGui::Selectable(label,selected);

  // the row moves text down to line up with the sample picker; this cell
  // is as tall as the picker and centers its own text, so start at the top
  ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset=0.0f;
  const float labelWidth=ImGui::CalcTextSize(label,NULL,true).x;
  const ImVec2 cellSize(MAX(labelWidth,fingerSize()),fingerSize());
  return ImGui::Selectable(label,selected,ImGuiSelectableFlags_SpanAvailWidth,cellSize);
}

// --- table headings ----------------------------------------------------------
//
// The bar with the column titles on top of a table ("Pat", "Osc", "Name").
// Stock's is square and tight around the text. In PocketTerm mode it has
// padding and the same rounded corners as the buttons. Two kinds:
// - tables that scroll with their screen: beginTitleRow()
// - tables with a scroll bar of their own: reserveTitleBar() and
//   drawTitleBar(), so the scroll bar starts below the heading

static const float titlePadding=8.0f;

// Height of the bar in the current font.
float FurnaceGUI::titleBarHeight() {
  return ImGui::GetTextLineHeight()+2.0f*titlePadding*dpiScale;
}

// A fixed column with a title wider than its contents: room for the title.
float FurnaceGUI::titleColumnWidth(float stockWidth, const char* title) {
  if (!settings.pocketTermMode) return stockWidth;
  return MAX(stockWidth,ImGui::CalcTextSize(title).x+2.0f*titlePadding*dpiScale);
}

// Square lines around the table or through its heading don't go with the
// rounded bar. The lighter lines between the rows and columns stay.
static void hideStrongTableLines(ImGuiTable* table) {
  table->BorderColorStrong=0;
}

// Use instead of ImGui::TableNextRow(ImGuiTableRowFlags_Headers), then add
// the titles as usual. hasControls: the row also holds buttons or
// checkboxes, so it's as tall as those.
void FurnaceGUI::beginTitleRow(bool hasControls) {
  ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
  if (!settings.pocketTermMode) return;

  ImGuiTable* table=ImGui::GetCurrentTable();
  const ImGuiStyle& style=ImGui::GetStyle();
  const float barHeight=hasControls?ImGui::GetFrameHeight():titleBarHeight();

  // our own bar instead of the row's square background
  table->RowBgColor[0]=0;
  hideStrongTableLines(table);

  // padding around every title; beside controls, titles line up with them
  table->RowCellPaddingY=hasControls?0.0f:titlePadding*dpiScale;
  table->RowTextBaseline=hasControls?style.FramePadding.y:0.0f;
  table->RowIndentOffsetX+=titlePadding*dpiScale;
  for (int i=0; i<table->ColumnsCount; i++) {
    table->Columns[i].Flags|=ImGuiTableColumnFlags_IndentEnable;
  }
  // the next row adds the same cell padding, so the gap below the bar
  // matches the gap between the other rows
  table->RowPosY2=table->RowPosY1+barHeight+style.CellPadding.y;

  // draw the bar behind all columns. ImGui only allows that from inside a
  // cell: enter the first one, then leave it for the caller to fill
  ImGui::TableSetColumnIndex(0);
  const ImVec2 barMin(table->WorkRect.Min.x,table->RowPosY1);
  const ImVec2 barMax(table->WorkRect.Max.x,table->RowPosY1+barHeight);
  ImGui::TablePushBackgroundChannel();
  table->InnerWindow->DrawList->AddRectFilled(barMin,barMax,ImGui::GetColorU32(ImGuiCol_TableHeaderBg),style.FrameRounding);
  ImGui::TablePopBackgroundChannel();
  ImGui::TableEndCell(table);
  table->CurrentColumn=-1;
}

// Leaves room for the bar above the table and returns where it goes. Call
// right before BeginTable(), and skip the stock heading in PocketTerm mode.
ImVec2 FurnaceGUI::reserveTitleBar() {
  const ImVec2 pos=ImGui::GetCursorScreenPos();
  if (settings.pocketTermMode) {
    const float gap=ImGui::GetStyle().CellPadding.y;
    ImGui::SetCursorScreenPos(ImVec2(pos.x,pos.y+titleBarHeight()+gap));
  }
  return pos;
}

// Draws the bar, with one title per column. Call just before EndTable():
// only then are the column positions known.
void FurnaceGUI::drawTitleBar(const ImVec2& pos, std::initializer_list<const char*> titles) {
  if (!settings.pocketTermMode) return;

  // the table scrolls in a window of its own; the bar is outside it
  ImGuiTable* table=ImGui::GetCurrentTable();
  hideStrongTableLines(table);
  ImDrawList* dl=table->OuterWindow->DrawList;
  const ImVec2 barEnd(table->OuterRect.Max.x,pos.y+titleBarHeight());
  dl->AddRectFilled(pos,barEnd,ImGui::GetColorU32(ImGuiCol_TableHeaderBg),ImGui::GetStyle().FrameRounding);

  const float padding=titlePadding*dpiScale;
  int column=0;
  for (const char* title: titles) {
    if (column>=table->ColumnsCount) break;
    const ImVec2 textPos(table->Columns[column].WorkMinX+padding,pos.y+padding);
    dl->AddText(textPos,ImGui::GetColorU32(ImGuiCol_Text),title);
    column++;
  }
}

// --- slider labels ---------------------------------------------------------
//
// A slider's label sits to its right, in whatever room the slider leaves
// (about a third of the space). With 26px text long labels such as
// "Feedback" get cut off. In PocketTerm mode a label that doesn't fit
// beside its slider goes on its own line above it, and the slider takes
// the whole width. Used by CWSliderScalar, so every such slider in
// Furnace follows the same rule.

// Returns the label to hand to ImGui: the same one, or (after drawing the
// label above) a copy in hiddenLabel that ImGui won't draw again.
const char* FurnaceGUI::fitSliderLabel(const char* label, String& hiddenLabel) {
  if (!settings.pocketTermMode) return label;

  // the caller chose a width itself: leave its layout alone
  if (GImGui->NextItemData.HasFlags & ImGuiNextItemDataFlags_HasWidth) return label;

  // nothing to show (e.g. "##WGShape")
  const char* labelEnd=ImGui::FindRenderedTextEnd(label);
  if (labelEnd==label) return label;

  const float labelWidth=ImGui::CalcTextSize(label,labelEnd).x;
  const float sliderWidth=ImGui::CalcItemWidth();
  const float rest=ImGui::GetContentRegionAvail().x;
  const float gap=ImGui::GetStyle().ItemInnerSpacing.x;
  if (sliderWidth+gap+labelWidth<=rest) return label; // fits beside

  // In a table, ImGui gives a cell's first line the text offset of the
  // previous cell's last line ("FIXME-TABLE" in imgui_tables.cpp). After a
  // slider that offset is its frame padding, which pushed this label down,
  // so labels in neighbouring cells didn't line up. Start it at the top.
  GImGui->CurrentWindow->DC.CurrLineTextBaseOffset=0.0f;
  ImGui::TextUnformatted(label,labelEnd);
  ImGui::SetNextItemWidth(rest);
  hiddenLabel="##";
  hiddenLabel+=label;
  return hiddenLabel.c_str();
}

// --- macro editor -----------------------------------------------------------

// Height of a bit macro's graph (e.g. OpMask: one row per operator, each
// labeled op1...op4). Stock Furnace makes a collapsed macro 32px tall,
// which at 26px text piles the labels on top of each other. In PocketTerm
// mode the graph is at least one text line per bit, open or collapsed.
float FurnaceGUI::bitMacroHeight(const FurnaceGUIMacroDesc& macro) {
  const bool open=(macro.macro->open&1);
  const float stockHeight=open?(macro.height*dpiScale):(32.0f*dpiScale);
  if (!settings.pocketTermMode) return stockHeight;

  const int bits=macro.max; // for a bit macro, max is its number of bits
  return MAX(stockHeight,bits*ImGui::GetTextLineHeight());
}

// --- FM instrument editor ---------------------------------------------------

// The algorithm picture (or the FM preview, when switched to it) with its
// tap/hold handling. Stock: 48px tall beside the sliders. PocketTerm: a
// row of its own at the top (see insTabFM), as tall as a share of the
// screen so the operator boxes are easy to read.
static const float fmAlgorithmShareOfScreen=0.15f; // of canvasH, about 72px

float FurnaceGUI::fmAlgorithmBoxHeight() {
  if (!settings.pocketTermMode) return 48.0f*dpiScale;
  return fmAlgorithmShareOfScreen*canvasH;
}

void FurnaceGUI::drawFMAlgorithmBox(DivInstrument* ins, float height) {
  const ImVec2 size(ImGui::GetContentRegionAvail().x,height);
  if (fmPreviewOn) {
    drawFMPreview(size);
    if (!fmPreviewPaused) {
      renderFMPreview(ins,1);
      WAKE_UP;
    }
  } else {
    drawAlgorithm(ins->fm.alg,FM_ALGS_4OP,size);
  }
  kvsConfig(ins); // taps on the picture: TL scaling, preview toggle
}

// --- whole-UI style ----------------------------------------------------------

// Style changes for every screen, applied with the rest of the UI settings.
void FurnaceGUI::applyPocketTermStyle(ImGuiStyle& sty) {
  if (!settings.pocketTermMode) return;

  // tabs that don't fit used to shrink until their labels were cut off
  // ("OP1 ..."); now they keep their full labels and the tab bar scrolls
  sty.TabMinWidthShrink=FLT_MAX;

  // scroll bars twice the stock width, easy to grab with a finger
  const float scrollbarGrowth=2.0f;
  sty.ScrollbarSize*=scrollbarGrowth;

  // list rows are taller than their text (dataListRowHeight): keep the
  // labels in the middle of the row
  sty.SelectableTextAlign.y=0.5f;

  // flat look: controls, the pencil's circles, windows, pop-ups and panels
  // stand out by their fill color alone, without outlines
  sty.FrameBorderSize=0.0f;
  sty.WindowBorderSize=0.0f;
  sty.ChildBorderSize=0.0f;
  sty.PopupBorderSize=0.0f;
  sty.TabBorderSize=0.0f;
  sty.TabBarBorderSize=0.0f;
}

// --- dialogs ----------------------------------------------------------------
//
// Warning and error dialogs (e.g. "save before quitting?" after Alt+F4)
// size themselves to their text, which left small buttons hard to tap.
// In PocketTerm mode they span most of the screen, use 26px text, and
// their buttons split the row evenly, as tall as the toolbar buttons.

// Call right before ImGui::BeginPopupModal of an auto-resizing dialog.
void FurnaceGUI::sizeNextDialog() {
  if (!settings.pocketTermMode) return;
  const float shareOfScreenWidth=0.9f;
  const float width=shareOfScreenWidth*canvasW;
  ImGui::SetNextWindowSizeConstraints(ImVec2(width,0.0f),ImVec2(width,FLT_MAX));
}

// Where the dialog's message wraps: stock wraps at the screen width (the
// dialog grows to fit); PocketTerm wraps at the dialog's fixed edge.
float FurnaceGUI::dialogTextWrapPos() {
  if (!settings.pocketTermMode) return canvasW;
  return 0.0f; // 0 = the window's right edge
}

// Size of a dialog button, given how many buttons (this one included)
// are still to come on its row. (0,0) in stock mode: sized to the label.
ImVec2 FurnaceGUI::dialogButtonSize(int buttonsLeftInRow) {
  if (!settings.pocketTermMode) return ImVec2(0.0f,0.0f);
  return ImVec2(rowItemWidth(buttonsLeftInRow),mobileMenuTabHeight());
}

// --- chip picker ------------------------------------------------------------
//
// The chip list (Chips "+", change chip, new song...) is 500x200px, which
// at 26px makes the pop-up wider than the screen. In PocketTerm mode it
// fills the space it has instead: in a window (Chips "+") the rest of the
// window, with at least a share of the screen; in a pop-up the area beside
// the play strip, so ImGui can keep the whole pop-up on screen.
static const float chipPickerMinShareOfScreen=0.5f; // of canvasH

ImVec2 FurnaceGUI::chipPickerListSize(bool fullWidth) {
  if (!settings.pocketTermMode) {
    return ImVec2(fullWidth?ImGui::GetContentRegionAvail().x:500.0f*dpiScale,200.0f*dpiScale);
  }
  const ImVec2 avail=ImGui::GetContentRegionAvail();
  if (fullWidth) {
    // in a window: down to the bottom, or taller (the window scrolls)
    return ImVec2(avail.x,MAX(avail.y,chipPickerMinShareOfScreen*canvasH));
  }

  // in a pop-up: the area beside the strip, minus the pop-up's padding and
  // the gap ImGui keeps between a pop-up and the screen edge
  const ImGuiStyle& style=ImGui::GetStyle();
  const ImVec2 area=sceneArea().GetSize();
  return ImVec2(
    area.x-2.0f*(style.WindowPadding.x+style.DisplaySafeAreaPadding.x),
    area.y-ImGui::GetCursorPosY()-style.WindowPadding.y-2.0f*style.DisplaySafeAreaPadding.y
  );
}

// Each chip in the list: as wide as the list (stock: 500px).
ImVec2 FurnaceGUI::chipPickerItemSize() {
  if (!settings.pocketTermMode) return ImVec2(500.0f*dpiScale,0.0f);
  return ImVec2(0.0f,0.0f);
}

// --- touch input ----------------------------------------------------------
//
// Furnace hands finger events to ImGui as mouse events. Stock Furnace
// passes them straight through, which on a touch screen causes two
// problems that PocketTerm mode fixes:
//
// 1. Tabs (and other items that may overlap) only react to a press if the
//    pointer was already over them on the previous frame. A finger jumps
//    to the new spot and presses in the same frame, so the first tap only
//    "hovers" and a second tap is needed. Fix: move first, press on the
//    next frame.
// 2. After the finger lifts, ImGui still thinks the pointer is there, so
//    the item stays hovered and its tooltip stays up. Fix: once the
//    release has been seen, move the pointer off screen, like a finger
//    that has left the glass.
//
// The events wait in touchQueue and feedTouchToImGui() hands them over,
// one press or release per frame so a quick tap is never lost.
//
// On the PocketTerm a tap can reach Furnace twice: as a finger event and
// as a mouse click (XWayland offers the touch screen both ways). Both go
// through the queue, and a press while already pressed (or a release
// while already released) is dropped, so one tap stays one press.

void FurnaceGUI::touchMoveTo(float x, float y) {
  if (!settings.pocketTermMode) {
    ImGui::GetIO().AddMousePosEvent(x,y);
    return;
  }
  touchQueue.push_back({TOUCH_EVENT_MOVE,x,y});
}

void FurnaceGUI::touchPress() {
  if (!settings.pocketTermMode) {
    ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left,true);
    return;
  }
  if (touchQueuedDown) return; // same tap, seen as finger and as mouse
  touchQueuedDown=true;
  touchQueue.push_back({TOUCH_EVENT_PRESS,0.0f,0.0f});
}

void FurnaceGUI::touchRelease() {
  if (!settings.pocketTermMode) {
    ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left,false);
    return;
  }
  if (!touchQueuedDown) return; // same tap, seen as finger and as mouse
  touchQueuedDown=false;
  touchQueue.push_back({TOUCH_EVENT_RELEASE,0.0f,0.0f});
  // the finger has left: no item should stay hovered
  touchQueue.push_back({TOUCH_EVENT_MOVE,-FLT_MAX,-FLT_MAX});
}

// In PocketTerm mode, left-button mouse events (which is how taps often
// arrive) go through the touch queue too, instead of straight to ImGui.
// Returns true if it took the event; ImGui's SDL backend must then not
// see it as well. Other buttons and the wheel go to ImGui as usual.
bool FurnaceGUI::queueMouseAsTouch(const SDL_Event& ev) {
  if (!settings.pocketTermMode) return false;
  // same scaling ImGui's SDL backend applies (high DPI)
  const float scale=ImGui::GetIO().InputScale;

  switch (ev.type) {
    case SDL_MOUSEMOTION:
      touchMoveTo(ev.motion.x*scale,ev.motion.y*scale);
      return true;
    case SDL_MOUSEBUTTONDOWN:
      if (ev.button.button!=SDL_BUTTON_LEFT) return false;
      touchMoveTo(ev.button.x*scale,ev.button.y*scale);
      touchPress();
      return true;
    case SDL_MOUSEBUTTONUP:
      if (ev.button.button!=SDL_BUTTON_LEFT) return false;
      touchMoveTo(ev.button.x*scale,ev.button.y*scale);
      touchRelease();
      return true;
  }
  return false;
}

// Call once per frame, after polling events and before ImGui::NewFrame().
void FurnaceGUI::feedTouchToImGui() {
  ImGuiIO& io=ImGui::GetIO();
  bool movedThisFrame=false;
  while (!touchQueue.empty()) {
    const PocketTermTouchEvent next=touchQueue.front();
    if (next.type==TOUCH_EVENT_MOVE) {
      io.AddMousePosEvent(next.x,next.y);
      movedThisFrame=true;
      touchQueue.pop_front();
      continue;
    }
    // a press or release: if the pointer moved this frame, wait a frame so
    // ImGui sees what is under it first
    if (movedThisFrame) break;
    io.AddMouseButtonEvent(ImGuiMouseButton_Left,next.type==TOUCH_EVENT_PRESS);
    touchQueue.pop_front();
    break;
  }
  if (!touchQueue.empty()) WAKE_UP; // keep drawing frames until it's all handed over
}

// How far (in pixels, squared) a finger may wander during a tap before
// ImGui treats it as a swipe that scrolls the window. A swipe cancels the
// tap, so stock Furnace's 4px makes slightly wobbly taps on a button in a
// scrolling screen do nothing.
float FurnaceGUI::inertialScrollTolerance() {
  float tolerance=4.0f*dpiScale;
  if (settings.pocketTermMode) {
    const float fingerWobble=12.0f; // a fingertip rolls a few pixels when tapping
    tolerance=fingerWobble*dpiScale;
  }
  return tolerance*tolerance;
}

// Tooltips are for hovering a mouse. On a touch screen they pop up under
// the finger on every tap and hide what's being tapped, so PocketTerm mode
// hides them all. Call right before ImGui::Render().
void FurnaceGUI::hideTooltips() {
  if (!settings.pocketTermMode) return;
  for (ImGuiWindow* window: GImGui->Windows) {
    if (window->Flags & ImGuiWindowFlags_Tooltip) window->Hidden=true;
  }
}

// --- scene windows --------------------------------------------------------

// Position and size of a mobile scene window: right of the play strip
// (below it in portrait), sliding along as the menu opens. Same numbers as
// the stock scene windows (e.g. drawSampleEdit).
void FurnaceGUI::placeMobileSceneWindow() {
  const ImRect area=sceneArea();
  const float pianoHeight=pianoOpen?(portrait?0.4f*canvasW:0.3f*canvasH):0.0f;
  // the window slides away from the menu as it opens
  const ImVec2 slide=portrait?ImVec2(0.0f,mobileMenuPos*-0.65f*canvasH):ImVec2(mobileMenuWidth()*mobileMenuPos,0.0f);
  patWindowPos=area.Min+slide;
  patWindowSize=ImVec2(area.GetWidth(),area.GetHeight()-pianoHeight);
  ImGui::SetNextWindowPos(patWindowPos);
  ImGui::SetNextWindowSize(patWindowSize);
}

// Song and Other live inside the menu in stock mobile UI. In PocketTerm
// mode they open as screens of their own, like Sample: placed like the
// other scenes, with 26px text.
void FurnaceGUI::drawMenuScene() {
  const bool isSong=(mobScene==GUI_SCENE_SONG);
  placeMobileSceneWindow();
  if (ImGui::Begin(isSong?"Song":"Other",NULL,globalWinFlags,isSong?_("Song"):_("Other"))) {
    ImGui::PushFont(NULL,pocketTermFontSize());
    if (isSong) {
      drawMobileSongContent();
    } else {
      drawMobileOtherContent();
    }
    ImGui::PopFont();
  }
  ImGui::End();
}

// A fixed stock size (e.g. a mixer slider's width), grown in PocketTerm
// mode by as much as the text grows (26px vs the normal font size), so the
// control stays in proportion with its bigger label.
float FurnaceGUI::scaleWithPocketTermFont(float stockSize) {
  if (!settings.pocketTermMode) return stockSize;
  return stockSize*pocketTermFontSize()/MAIN_FONT_SIZE;
}

// --- octave badge -----------------------------------------------------------
//
// The PocketTerm has no octave display on screen. In PocketTerm mode, when
// the octave changes (e.g. with < and >) a badge with the new octave shows
// in the middle of the screen, stays for a second, then fades out.

static const double octaveBadgeHoldSeconds=1.0;
static const double octaveBadgeFadeSeconds=0.3;
static const float octaveBadgeSizeShareOfScreen=0.3f; // of canvasH

void FurnaceGUI::drawOctaveBadge() {
  if (!settings.pocketTermMode) return;

  const double now=ImGui::GetTime();
  if (!octaveBadgeSeenOctave) {
    // first frame: remember the octave, but no badge at startup
    octaveBadgeSeenOctave=true;
    octaveBadgeOctave=curOctave;
  }
  if (curOctave!=octaveBadgeOctave) {
    octaveBadgeShownAt=now;
    octaveBadgeOctave=curOctave;
  }

  const double age=now-octaveBadgeShownAt;
  if (age>=octaveBadgeHoldSeconds+octaveBadgeFadeSeconds) return;
  WAKE_UP; // keep redrawing until the fade is over

  float opacity=1.0f;
  if (age>octaveBadgeHoldSeconds) {
    opacity=1.0f-(float)((age-octaveBadgeHoldSeconds)/octaveBadgeFadeSeconds);
  }

  // a rounded square in the middle of the area beside the play strip
  const float side=octaveBadgeSizeShareOfScreen*canvasH;
  const ImVec2 center=sceneArea().GetCenter();
  const ImVec2 boxMin(center.x-side*0.5f,center.y-side*0.5f);
  const ImVec2 boxMax(center.x+side*0.5f,center.y+side*0.5f);

  ImDrawList* dl=ImGui::GetForegroundDrawList();
  ImU32 boxColor=ImGui::GetColorU32(ImGuiCol_Button,opacity);
  ImU32 textColor=ImGui::GetColorU32(ImGuiCol_Text,opacity);
  dl->AddRectFilled(boxMin,boxMax,boxColor,ImGui::GetStyle().FrameRounding*2.0f);

  // small "Octave" label on top, big number below it
  ImFont* font=ImGui::GetFont();
  const char* label=_("Octave");
  const float labelSize=0.18f*side;
  const ImVec2 labelExtent=font->CalcTextSizeA(labelSize,FLT_MAX,0.0f,label);
  dl->AddText(font,labelSize,ImVec2(center.x-labelExtent.x*0.5f,boxMin.y+0.08f*side),textColor,label);

  const String number=fmt::sprintf("%d",curOctave);
  const float numberSize=0.6f*side;
  const ImVec2 numberExtent=font->CalcTextSizeA(numberSize,FLT_MAX,0.0f,number.c_str());
  dl->AddText(font,numberSize,ImVec2(center.x-numberExtent.x*0.5f,boxMax.y-0.08f*side-numberExtent.y),textColor,number.c_str());
}

// --- default colors: Dracula ------------------------------------------------
//
// A PocketTerm build (cmake -DPOCKETTERM=ON) starts with the Dracula theme
// (draculatheme.com). Like the other build defaults it only applies when
// furnace.cfg has no color of its own, and Settings > Color > Reset
// defaults goes back to it. Stock builds keep Furnace's own colors.

#ifdef POCKETTERM
// the Dracula palette, as 0xRRGGBB
static const unsigned int draculaBackground=0x282a36;
static const unsigned int draculaDarker=0x21222c; // pop-ups and gutters
static const unsigned int draculaCurrentLine=0x44475a;
static const unsigned int draculaForeground=0xf8f8f2;
static const unsigned int draculaComment=0x6272a4;
static const unsigned int draculaCyan=0x8be9fd;
static const unsigned int draculaGreen=0x50fa7b;
static const unsigned int draculaOrange=0xffb86c;
static const unsigned int draculaPink=0xff79c6;
static const unsigned int draculaPurple=0xbd93f9;
static const unsigned int draculaRed=0xff5555;
static const unsigned int draculaYellow=0xf1fa8c;

struct ThemeColor {
  FurnaceGUIColors color;
  unsigned int rgb;
  unsigned char opacity; // 255 = solid
};

// Contrast rules, since ImGui draws all text in one color (Dracula's
// light foreground):
// - anything with text on it (buttons, tabs, fields) is a dark gray, and
//   "selected" or "on" is a deeper purple (purple over the background at
//   60%): light text stays readable on both. Full-strength lavender
//   under light text was hard to read.
// - outlines (frame borders, on in a PocketTerm build) in Dracula's
//   comment blue lift controls off the background.
// - small markers (slider handles, checkmarks, tab underline) use the
//   bright colors: pink, green.
static const unsigned char selectedOpacity=150; // purple over the background: about #7f68ab

static const ThemeColor draculaTheme[]={
  // windows and text
  {GUI_COLOR_BACKGROUND,draculaBackground,255},
  {GUI_COLOR_FRAME_BACKGROUND,draculaBackground,255},
  {GUI_COLOR_FRAME_BACKGROUND_CHILD,draculaBackground,255},
  {GUI_COLOR_FRAME_BACKGROUND_POPUP,draculaDarker,255},
  {GUI_COLOR_MODAL_BACKDROP,0x000000,140},
  {GUI_COLOR_HEADER,draculaCurrentLine,255},
  {GUI_COLOR_TEXT,draculaForeground,255},
  {GUI_COLOR_TEXT_DISABLED,draculaComment,255},
  {GUI_COLOR_ACCENT_PRIMARY,draculaPurple,255},
  {GUI_COLOR_ACCENT_SECONDARY,draculaPink,255},
  {GUI_COLOR_TITLE_INACTIVE,draculaDarker,255},
  {GUI_COLOR_TITLE_COLLAPSED,draculaDarker,255},
  {GUI_COLOR_TITLE_BACKGROUND_ACTIVE,draculaCurrentLine,255},
  {GUI_COLOR_MENU_BAR,draculaDarker,255},
  {GUI_COLOR_BORDER,draculaComment,255},
  {GUI_COLOR_BORDER_SHADOW,0x000000,0},
  {GUI_COLOR_SEPARATOR,draculaCurrentLine,255},
  {GUI_COLOR_SEPARATOR_HOVER,draculaPurple,255},
  {GUI_COLOR_SEPARATOR_ACTIVE,draculaPink,255},
  {GUI_COLOR_TEXT_SELECTION,draculaPurple,100},
  {GUI_COLOR_TEXT_LINK,draculaCyan,255},
  {GUI_COLOR_INPUT_TEXT_CURSOR,draculaForeground,255},
  {GUI_COLOR_TREE_LINES,draculaComment,255},

  // scroll bars
  {GUI_COLOR_SCROLL_BACKGROUND,draculaDarker,255},
  {GUI_COLOR_SCROLL,draculaCurrentLine,255},
  {GUI_COLOR_SCROLL_HOVER,draculaComment,255},
  {GUI_COLOR_SCROLL_ACTIVE,draculaPurple,255},

  // buttons, tabs, fields: dark gray, "selected" deep purple
  {GUI_COLOR_BUTTON,draculaCurrentLine,255},
  {GUI_COLOR_BUTTON_HOVER,draculaComment,255},
  {GUI_COLOR_BUTTON_ACTIVE,draculaPurple,selectedOpacity},
  {GUI_COLOR_TAB,draculaCurrentLine,255},
  {GUI_COLOR_TAB_HOVER,draculaComment,255},
  {GUI_COLOR_TAB_ACTIVE,draculaPurple,selectedOpacity},
  {GUI_COLOR_TAB_SELECTED_OVERLINE,draculaPink,255},
  {GUI_COLOR_TAB_UNFOCUSED,draculaCurrentLine,255},
  {GUI_COLOR_TAB_UNFOCUSED_ACTIVE,draculaPurple,selectedOpacity},
  {GUI_COLOR_TAB_DIMMED_SELECTED_OVERLINE,draculaPink,255},
  {GUI_COLOR_IMGUI_HEADER,draculaCurrentLine,255},
  {GUI_COLOR_IMGUI_HEADER_HOVER,draculaComment,255},
  {GUI_COLOR_IMGUI_HEADER_ACTIVE,draculaPurple,selectedOpacity},
  {GUI_COLOR_RESIZE_GRIP,draculaCurrentLine,255},
  {GUI_COLOR_RESIZE_GRIP_HOVER,draculaComment,255},
  {GUI_COLOR_RESIZE_GRIP_ACTIVE,draculaPurple,255},
  {GUI_COLOR_WIDGET_BACKGROUND,draculaCurrentLine,255},
  {GUI_COLOR_WIDGET_BACKGROUND_HOVER,draculaComment,255},
  {GUI_COLOR_WIDGET_BACKGROUND_ACTIVE,draculaComment,255},
  {GUI_COLOR_TOGGLE_OFF,draculaCurrentLine,255},
  {GUI_COLOR_TOGGLE_ON,draculaPurple,selectedOpacity},
  {GUI_COLOR_CHECKBOX_BACKGROUND_ACTIVE,draculaPurple,selectedOpacity},

  // small bright markers
  {GUI_COLOR_SLIDER_GRAB,draculaPink,255},
  {GUI_COLOR_SLIDER_GRAB_ACTIVE,draculaGreen,255},
  {GUI_COLOR_CHECK_MARK,draculaGreen,255},

  // tables, docking, navigation
  {GUI_COLOR_TABLE_HEADER,draculaCurrentLine,255},
  {GUI_COLOR_TABLE_BORDER_HARD,draculaComment,255},
  {GUI_COLOR_TABLE_BORDER_SOFT,draculaCurrentLine,255},
  {GUI_COLOR_TABLE_ROW_EVEN,0x000000,0},
  {GUI_COLOR_TABLE_ROW_ODD,draculaForeground,15},
  {GUI_COLOR_DOCKING_PREVIEW,draculaPurple,180},
  {GUI_COLOR_DOCKING_EMPTY,draculaBackground,255},
  {GUI_COLOR_DRAG_DROP_TARGET,draculaYellow,230},
  {GUI_COLOR_NAV_HIGHLIGHT,draculaPurple,255},
  {GUI_COLOR_NAV_WIN_HIGHLIGHT,draculaForeground,180},
  {GUI_COLOR_NAV_WIN_BACKDROP,draculaComment,50},
  {GUI_COLOR_PLOT_LINES,draculaPurple,255},
  {GUI_COLOR_PLOT_LINES_HOVER,draculaPink,255},
  {GUI_COLOR_PLOT_HISTOGRAM,draculaCyan,255},
  {GUI_COLOR_PLOT_HISTOGRAM_HOVER,draculaCyan,255},

  // hints
  {GUI_COLOR_SONG_LOOP,draculaPurple,100},
  {GUI_COLOR_DESTRUCTIVE,draculaRed,255},
  {GUI_COLOR_WARNING,draculaOrange,255},
  {GUI_COLOR_ERROR,draculaRed,255},

  // file browser
  {GUI_COLOR_FILE_DIR,draculaCyan,255},
  {GUI_COLOR_FILE_SONG_NATIVE,draculaGreen,255},
  {GUI_COLOR_FILE_SONG_IMPORT,draculaGreen,255},
  {GUI_COLOR_FILE_INSTR,draculaPink,255},
  {GUI_COLOR_FILE_AUDIO,draculaYellow,255},
  {GUI_COLOR_FILE_AUDIO_COMPRESSED,draculaYellow,255},
  {GUI_COLOR_FILE_WAVE,draculaOrange,255},
  {GUI_COLOR_FILE_VGM,draculaPurple,255},
  {GUI_COLOR_FILE_ZSM,draculaPurple,255},
  {GUI_COLOR_FILE_FONT,draculaForeground,255},
  {GUI_COLOR_FILE_OTHER,draculaComment,255},

  // volume meter
  {GUI_COLOR_VOLMETER_LOW,draculaGreen,255},
  {GUI_COLOR_VOLMETER_HIGH,draculaYellow,255},
  {GUI_COLOR_VOLMETER_PEAK,draculaRed,255},

  // FM editor: modulators cyan, carriers pink, so they're easy to tell apart
  {GUI_COLOR_FM_ALG_BG,draculaDarker,255},
  {GUI_COLOR_FM_ALG_LINE,draculaComment,255},
  {GUI_COLOR_FM_MOD,draculaCyan,255},
  {GUI_COLOR_FM_PRIMARY_MOD,draculaCyan,255},
  {GUI_COLOR_FM_SECONDARY_MOD,draculaCyan,255},
  {GUI_COLOR_FM_BORDER_MOD,draculaComment,255},
  {GUI_COLOR_FM_BORDER_SHADOW_MOD,0x000000,0},
  {GUI_COLOR_FM_CAR,draculaPink,255},
  {GUI_COLOR_FM_PRIMARY_CAR,draculaPink,255},
  {GUI_COLOR_FM_SECONDARY_CAR,draculaPink,255},
  {GUI_COLOR_FM_BORDER_CAR,draculaComment,255},
  {GUI_COLOR_FM_BORDER_SHADOW_CAR,0x000000,0},
  {GUI_COLOR_FM_ENVELOPE,draculaCyan,255},
  {GUI_COLOR_FM_ENVELOPE_SUS_GUIDE,draculaComment,200},
  {GUI_COLOR_FM_ENVELOPE_RELEASE,draculaPink,200},
  {GUI_COLOR_FM_SSG,draculaYellow,255},
  {GUI_COLOR_FM_WAVE,draculaGreen,255},

  // channels
  {GUI_COLOR_CHANNEL_FM,draculaCyan,255},
  {GUI_COLOR_CHANNEL_PULSE,draculaGreen,255},
  {GUI_COLOR_CHANNEL_NOISE,draculaForeground,255},
  {GUI_COLOR_CHANNEL_WAVE,draculaPink,255},
  {GUI_COLOR_CHANNEL_PCM,draculaOrange,255},
  {GUI_COLOR_CHANNEL_OP,draculaPurple,255},

  // pattern editor
  {GUI_COLOR_PATTERN_BG,draculaBackground,255},
  {GUI_COLOR_PATTERN_CURSOR,draculaPurple,130},
  {GUI_COLOR_PATTERN_SELECTION,draculaPurple,70},
  {GUI_COLOR_PATTERN_HI_1,draculaCurrentLine,140},
  {GUI_COLOR_PATTERN_HI_2,draculaComment,110},
  {GUI_COLOR_PATTERN_ROW_INDEX,draculaCyan,255},
  {GUI_COLOR_PATTERN_ROW_INDEX_HI1,draculaYellow,255},
  {GUI_COLOR_PATTERN_ROW_INDEX_HI2,draculaPink,255},
  {GUI_COLOR_PATTERN_ACTIVE,draculaForeground,255},
  {GUI_COLOR_PATTERN_INACTIVE,draculaComment,255},
  {GUI_COLOR_PATTERN_INS,draculaCyan,255},
  {GUI_COLOR_PATTERN_VOLUME_MAX,draculaGreen,255},
  {GUI_COLOR_PATTERN_EFFECT_INVALID,draculaRed,255},
  {GUI_COLOR_PATTERN_EFFECT_PITCH,draculaYellow,255},
  {GUI_COLOR_PATTERN_EFFECT_VOLUME,draculaGreen,255},
  {GUI_COLOR_PATTERN_EFFECT_PANNING,draculaCyan,255},
  {GUI_COLOR_PATTERN_EFFECT_SONG,draculaRed,255},
  {GUI_COLOR_PATTERN_EFFECT_TIME,draculaPurple,255},
  {GUI_COLOR_PATTERN_EFFECT_SPEED,draculaPink,255},
  {GUI_COLOR_PATTERN_EFFECT_SYS_PRIMARY,draculaOrange,255},
  {GUI_COLOR_PATTERN_EFFECT_SYS_SECONDARY,draculaYellow,255},
  {GUI_COLOR_PATTERN_EFFECT_MISC,draculaForeground,255},

  // orders
  {GUI_COLOR_ORDER_ROW_INDEX,draculaCyan,255},
  {GUI_COLOR_ORDER_ACTIVE,draculaPurple,90},
  {GUI_COLOR_ORDER_SELECTED,draculaPink,70},
  {GUI_COLOR_ORDER_SIMILAR,draculaCyan,255},
  {GUI_COLOR_ORDER_INACTIVE,draculaForeground,255},
};
#endif

// Furnace's default for one color, or the Dracula one in a PocketTerm build.
unsigned int FurnaceGUI::defaultGUIColor(int color) {
#ifdef POCKETTERM
  for (const ThemeColor& themeColor: draculaTheme) {
    if (themeColor.color!=color) continue;
    const unsigned int rgb=themeColor.rgb;
    return IM_COL32((rgb>>16)&0xff,(rgb>>8)&0xff,rgb&0xff,themeColor.opacity);
  }
#endif
  return guiColors[color].defaultColor;
}

// --- tab bars ---------------------------------------------------------------
//
// When tabs don't fit the width, ImGui scrolls the tab bar with two tiny
// arrows that can't be made bigger. In PocketTerm mode a row of two
// finger-sized buttons above the tab bar goes to the previous and next
// tab, each named after the tab it goes to.

// Use instead of ImGui::BeginTabBar().
bool FurnaceGUI::beginTabBar(const char* id, ImGuiTabBarFlags flags) {
  if (settings.pocketTermMode) drawTabBarArrows(id);
  return ImGui::BeginTabBar(id,flags);
}

// One of the two buttons: goes to `target` (NULL: there is no tab that
// way, so the button is greyed out).
static void tabArrowButton(ImGuiTabBar* bar, ImGuiTabItem* target, const char* icon, bool iconFirst, const char* id, const ImVec2& size) {
  String name;
  if (target!=NULL) {
    const char* fullName=ImGui::TabBarGetTabName(bar,target);
    name=String(fullName,ImGui::FindRenderedTextEnd(fullName)); // without "##id"
  }
  const String label=iconFirst?fmt::sprintf("%s %s%s",icon,name,id):fmt::sprintf("%s %s%s",name,icon,id);

  ImGui::BeginDisabled(target==NULL);
  if (ImGui::Button(label.c_str(),size) && target!=NULL) {
    ImGui::TabBarQueueFocus(bar,target);
  }
  ImGui::EndDisabled();
}

// The previous/next row. Uses what the tab bar looked like last frame
// (ImGui keeps it), so nothing shows on its very first frame, nor while
// every tab fits.
void FurnaceGUI::drawTabBarArrows(const char* id) {
  ImGuiTabBar* bar=GImGui->TabBars.GetByKey(ImGui::GetID(id));
  if (bar==NULL || bar->Tabs.Size<2) return;
  const bool allTabsFit=(bar->WidthAllTabs<=bar->BarRect.GetWidth());
  if (allTabsFit) return;

  ImGuiTabItem* selected=ImGui::TabBarFindTabByID(bar,bar->SelectedTabId);
  if (selected==NULL) return;
  const int order=ImGui::TabBarGetTabOrder(bar,selected);
  ImGuiTabItem* previous=(order>0)?&bar->Tabs[order-1]:NULL;
  ImGuiTabItem* next=(order+1<bar->Tabs.Size)?&bar->Tabs[order+1]:NULL;

  const ImVec2 size(rowItemWidth(2),fingerSize());
  tabArrowButton(bar,previous,ICON_FA_CHEVRON_LEFT,true,"##TabPrevious",size);
  ImGui::SameLine();
  tabArrowButton(bar,next,ICON_FA_CHEVRON_RIGHT,false,"##TabNext",size);
}

// --- small buttons ------------------------------------------------------------

// Use instead of ImGui::SmallButton(). A small button drops the frame
// padding above and below its text, so it stays smaller than a finger; in
// PocketTerm mode it's a normal (finger-sized) button instead. Takes the
// width from SetNextItemWidth, if one was set.
bool FurnaceGUI::smallButton(const char* label) {
  if (!settings.pocketTermMode) return ImGui::SmallButton(label);
  const bool hasWidth=(GImGui->NextItemData.HasFlags & ImGuiNextItemDataFlags_HasWidth);
  const float width=hasWidth?GImGui->NextItemData.Width:0.0f;
  return ImGui::Button(label,ImVec2(width,0.0f));
}

// Width of the macro editor's left column (macro names, length, mode
// buttons). `labelWidth` is stock Furnace's estimate for the widest name
// plus its open/close button. PocketTerm: the open/close button is
// finger-sized (wider than stock's estimate), and three finger-sized mode
// buttons share a row, so the column must fit both.
float FurnaceGUI::macroLeftColumnWidth(float labelWidth) {
  const float stockMinimum=120.0f*dpiScale;
  if (!settings.pocketTermMode) return MAX(stockMinimum,labelWidth);

  const ImGuiStyle& style=ImGui::GetStyle();
  const float labelWithBigButton=labelWidth+2.0f*style.FramePadding.x;
  const float threeButtons=3.0f*fingerSize()+2.0f*style.ItemSpacing.x;
  return MAX(labelWithBigButton,threeButtons);
}

// --- mixer ------------------------------------------------------------------

// The `size.x` to hand to chipMixer for each chip (horizontal layout).
// Stock: a fixed width. With finger-sized padding that left the volume
// slider and level meter about 29px wide. In PocketTerm mode the chips
// share the width left beside Master Volume, and every bar stays at
// least finger-wide (wider chips then scroll sideways).
// Call inside "##mixerPerChipContainer", before the first chip.
float FurnaceGUI::mixerChipWidth(float stockWidth) {
  if (!settings.pocketTermMode || settings.mixerLayout!=0 || e->song.systemLen<1) return stockWidth;

  const ImGuiStyle& style=ImGui::GetStyle();
  const float pad=style.FramePadding.x;
  // the chip name, written sideways, under the invert checkbox (as in chipMixer)
  const float nameStripWidth=ImGui::GetFontSize()+2.0f*pad;
  const bool hasMeterBar=(settings.mixerStyle==1); // a level meter beside the slider

  // each chip also gets a 1px separator and the gaps around it
  const float separatorAndGaps=dpiScale+2.0f*style.ItemSpacing.x;
  const float share=ImGui::GetContentRegionAvail().x/e->song.systemLen-separatorAndGaps;

  // chipMixer's drawn width, worked back to size.x: with a meter bar it is
  // 2*size.x - nameStripWidth + 2.5*pad, otherwise size.x + 1.5*pad
  const float fillWidth=hasMeterBar?(share+nameStripWidth-2.5f*pad)*0.5f:(share-1.5f*pad);
  const float fingerWideBars=nameStripWidth+fingerSize(); // slider = size.x - nameStripWidth
  return MAX(fillWidth,fingerWideBars);
}

// Text size for a chip's name, written sideways beside its volume slider.
// PocketTerm: shrunk just enough to show the whole name, but never below
// a readable size. 0 means "keep the current size".
float FurnaceGUI::mixerNameFontSize(const char* name, float maxLength) {
  if (!settings.pocketTermMode) return 0.0f;
  const float smallestReadable=14.0f*dpiScale;
  // try each size: letter widths are rounded to whole pixels, so the
  // length doesn't shrink evenly with the size
  float fontSize=ImGui::GetFontSize();
  while (fontSize>smallestReadable) {
    ImGui::PushFont(NULL,fontSize);
    const float length=ImGui::CalcTextSize(name).x;
    ImGui::PopFont();
    if (length<=maxLength) break;
    fontSize-=1.0f;
  }
  return fontSize;
}

// --- Chips screen -------------------------------------------------------------
//
// Under each chip's name is a row with its channel lights and an arrow that
// opens the chip's settings. Stock makes the arrow as tall as the lights
// (16px). In PocketTerm mode it's a finger-sized button at the right edge,
// with the lights in the middle of the row beside it.

// How much of the row the arrow takes, gap included.
float FurnaceGUI::sysConfigToggleWidth() {
  const float gap=ImGui::GetStyle().ItemSpacing.x;
  if (!settings.pocketTermMode) return ImGui::CalcTextSize(ICON_FA_CHEVRON_DOWN).x+gap;
  return fingerSize()+gap;
}

// Call right before drawing the lights.
void FurnaceGUI::centerSystemLEDs() {
  if (!settings.pocketTermMode) return;
  const float lightHeight=settings.iconSize*dpiScale; // as in drawSystemChannelInfo
  ImGui::SetCursorPosY(ImGui::GetCursorPosY()+MAX(0.0f,(fingerSize()-lightHeight)*0.5f));
}

// The arrow. Returns true when tapped. `rowStart` is where the row began
// (ImGui::GetCursorPos() before the lights).
bool FurnaceGUI::sysConfigToggle(bool opened, const ImVec2& rowStart, float stockHeight) {
  const char* label=opened?(ICON_FA_CHEVRON_UP "###OpenThing"):(ICON_FA_CHEVRON_DOWN "###OpenThing");
  if (!settings.pocketTermMode) {
    ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign,ImVec2(0.5f,0.5f));
    const bool tapped=ImGui::Selectable(label,false,0,ImVec2(0,stockHeight));
    ImGui::PopStyleVar();
    return tapped;
  }

  const float side=fingerSize();
  ImGui::SetCursorPos(rowStart);
  ImGui::SetCursorPosX(rowStart.x+ImGui::GetContentRegionAvail().x-side);
  return ImGui::Button(label,ImVec2(side,side));
}

// --- user presets -------------------------------------------------------------

// Height to keep free for the buttons at the bottom (Save and Close,
// Import, Import (replace), Export). They don't fit on one row in
// PocketTerm mode: 2 rows of 2.
float FurnaceGUI::userPresetsFooterHeight() {
  const int rows=settings.pocketTermMode?2:1;
  return rows*ImGui::GetFrameHeightWithSpacing();
}

// --- space between sections ---------------------------------------------------
//
// Sections of a screen (e.g. the instrument list and the editor below it)
// are set apart by the same space as the play strip and the screen content
// beside it: the strip's window padding plus the screen's (about 16px).

// Leaves that space. Nothing in stock Furnace.
void FurnaceGUI::sectionGap() {
  if (!settings.pocketTermMode) return;
  const ImGuiStyle& style=ImGui::GetStyle();
  const float navGap=2.0f*style.WindowPadding.x;
  // ImGui already leaves ItemSpacing.y above and below any item
  const float extra=MAX(0.0f,navGap-2.0f*style.ItemSpacing.y);
  ImGui::Dummy(ImVec2(0.0f,extra));
}

// Use instead of ImGui::Separator() between sections: stock draws a line,
// PocketTerm (no lines) leaves the section gap.
void FurnaceGUI::sectionBreak() {
  if (!settings.pocketTermMode) {
    ImGui::Separator();
    return;
  }
  sectionGap();
}

// --- tool windows (Other screen) --------------------------------------------------
//
// The Other screen's buttons open Furnace's tool windows (oscilloscope,
// statistics, grooves...). Stock mobile UI shows them as small floating
// windows with a tiny close button in the title bar. In PocketTerm mode
// each one fills the screen beside the play strip, at the big font, under
// a finger-sized Close bar. One at a time: opening a tool closes the last.

void FurnaceGUI::drawPocketTermToolWindows() {
  struct ToolWindow {
    bool* open;
    void (FurnaceGUI::*draw)();
    const char* title;
  };
  const ToolWindow tools[]={
    {&debugOpen,          &FurnaceGUI::drawDebug,          _("Debug")},
    {&csPlayerOpen,       &FurnaceGUI::drawCSPlayer,       _("Command Stream Player")},
    {&logOpen,            &FurnaceGUI::drawLog,            _("Log Viewer")},
    {&compatFlagsOpen,    &FurnaceGUI::drawCompatFlags,    _("Compatibility Flags")},
    {&statsOpen,          &FurnaceGUI::drawStats,          _("Statistics")},
    {&oscOpen,            &FurnaceGUI::drawOsc,            _("Oscilloscope")},
    {&chanOscOpen,        &FurnaceGUI::drawChanOsc,        _("Oscilloscope (per-channel)")},
    {&xyOscOpen,          &FurnaceGUI::drawXYOsc,          _("Oscilloscope (X-Y)")},
    {&volMeterOpen,       &FurnaceGUI::drawVolMeter,       _("Volume Meter")},
    {&groovesOpen,        &FurnaceGUI::drawGrooves,        _("Grooves")},
    {&regViewOpen,        &FurnaceGUI::drawRegView,        _("Register View")},
    {&memoryOpen,         &FurnaceGUI::drawMemory,         _("Memory Composition")},
    {&effectListOpen,     &FurnaceGUI::drawEffectList,     _("Effect List")},
    {&userPresetsOpen,    &FurnaceGUI::drawUserPresets,    _("User Systems")},
    {&refPlayerOpen,      &FurnaceGUI::drawRefPlayer,      _("Music Player")},
    {&patManagerOpen,     &FurnaceGUI::drawPatManager,     _("Pattern Manager")},
    {&tunerOpen,          &FurnaceGUI::drawTuner,          _("Tuner")},
    {&spectrumOpen,       &FurnaceGUI::drawSpectrum,       _("Spectrum")},
    {&backupsManagerOpen, &FurnaceGUI::drawBackupsManager, _("Backup Management")},
  };

  // one at a time: a tool opened since the last frame closes the one shown
  static bool* shownTool=NULL;
  if (shownTool!=NULL && !*shownTool) shownTool=NULL;
  const char* shownTitle="";
  for (const ToolWindow& tool: tools) {
    if (*tool.open && tool.open!=shownTool) {
      if (shownTool!=NULL) *shownTool=false;
      shownTool=tool.open;
    }
    if (tool.open==shownTool) shownTitle=tool.title;
  }

  const ImRect area=sceneArea();
  const float closeBarHeight=fingerSize()+2.0f*ImGui::GetStyle().WindowPadding.y;
  ImGui::PushFont(NULL,pocketTermFontSize());

  // the tool's own title bar is replaced by the Close bar
  globalWinFlags=ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoSavedSettings;
  for (const ToolWindow& tool: tools) {
    if (tool.open==shownTool) {
      ImGui::SetNextWindowPos(ImVec2(area.Min.x,area.Min.y+closeBarHeight));
      ImGui::SetNextWindowSize(ImVec2(area.GetWidth(),area.GetHeight()-closeBarHeight));
    }
    // drawn even when closed: a keyboard shortcut may open it from inside
    (this->*tool.draw)();
  }
  globalWinFlags=0;

  if (shownTool!=NULL) {
    ImGui::SetNextWindowPos(area.Min);
    ImGui::SetNextWindowSize(ImVec2(area.GetWidth(),closeBarHeight));
    if (ImGui::Begin("##PocketTermToolClose",NULL,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoSavedSettings)) {
      String closeLabel=fmt::sprintf(ICON_FA_TIMES "  %s",shownTitle);
      if (ImGui::Button(closeLabel.c_str(),ImVec2(-FLT_MIN,fingerSize()))) {
        *shownTool=false;
      }
    }
    ImGui::End();
  }
  ImGui::PopFont();
}
