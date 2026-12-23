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

#include "gui.h"
#include "misc/cpp/imgui_stdlib.h"
#include "IconsFontAwesome4.h"
#include <fmt/printf.h>
#include <imgui.h>

void FurnaceGUI::drawSysManager() {
  if (nextWindow==GUI_WINDOW_SYS_MANAGER) {
    sysManagerOpen=true;
    ImGui::SetNextWindowFocus();
    nextWindow=GUI_WINDOW_NOTHING;
  }
  if (!sysManagerOpen) return;
  if (mobileUI) {
    patWindowPos=(portrait?ImVec2(0.0f,(mobileMenuPos*-0.65*canvasH)):ImVec2((0.16*canvasH)+mobileMenuWidth()*mobileMenuPos,0.0f));
    patWindowSize=(portrait?ImVec2(canvasW,canvasH-(0.16*canvasW)):ImVec2(canvasW-(0.16*canvasH),canvasH));
    ImGui::SetNextWindowPos(patWindowPos);
    ImGui::SetNextWindowSize(patWindowSize);
  } else {
    //ImGui::SetNextWindowSizeConstraints(ImVec2(440.0f*dpiScale,400.0f*dpiScale),ImVec2(canvasW,canvasH));
  }
  if (ImGui::Begin("Chip Manager",&sysManagerOpen,globalWinFlags,_("Chip Manager"))) {
    ImGui::PushFont(NULL,pocketTermFontSize());
    ImGuiStorage* openedConfig=ImGui::GetStateStorage();
    // PocketTerm: at 26px the three options don't fit on one 640px line,
    // so each gets its own line
    const bool optionsOnOneLine=!settings.pocketTermMode;
    ImGui::Checkbox(_("Preserve channel order"),&preserveChanPos);
    if (optionsOnOneLine) ImGui::SameLine();
    ImGui::Checkbox(_("Clone channel data"),&sysDupCloneChannels);
    if (optionsOnOneLine) ImGui::SameLine();
    ImGui::Checkbox(_("Clone at end"),&sysDupEnd);

    // this is a "rack" style chip list
    int dispatchOff=0;
    for (int i=0; i<e->song.systemLen; i++) {
      String rackID=fmt::sprintf("SysEntry%d",i);
      String rackNameID=fmt::sprintf("SysName%d",i);
      const DivSysDef* sysDef=e->getSystemDef(e->song.system[i]);

      ImGui::PushID(i);
      if (ImGui::BeginChild(rackID.c_str(),ImVec2(0,0),ImGuiChildFlags_Borders|ImGuiChildFlags_AutoResizeY)) {
        // swap handle and name
        if (ImGui::Button(ICON_FA_ARROWS)) {
        }
        if (ImGui::BeginDragDropSource()) {
          sysToMove=i;
          ImGui::SetDragDropPayload("FUR_SYS",NULL,0,ImGuiCond_Once);
          ImGui::Button(ICON_FA_ARROWS "##SysDrag");
          ImGui::EndDragDropSource();
        } else if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip(_("(drag to swap chips)"));
        }
        if (ImGui::BeginDragDropTarget()) {
          const ImGuiPayload* dragItem=ImGui::AcceptDragDropPayload("FUR_SYS");
          if (dragItem!=NULL) {
            if (dragItem->IsDataType("FUR_SYS")) {
              if (sysToMove!=i && sysToMove>=0) {
                e->swapSystem(sysToMove,i,preserveChanPos);
                MARK_MODIFIED;
              }
              sysToMove=-1;
            }
          }
          ImGui::EndDragDropTarget();
        }
        ImGui::SameLine();
        float buttonInnerSize=ImGui::CalcTextSize(ICON_FA_CLONE).x;
        float buttonCount=settings.rackShowLEDs?3.0f:4.0f;
        float sideButtonSize=ImGui::GetStyle().ItemSpacing.x*buttonCount+buttonInnerSize*buttonCount+ImGui::GetStyle().FramePadding.x*2*buttonCount;
        ImGui::AlignTextToFramePadding();
        ImGui::ScrollText(ImGui::GetID(rackNameID.c_str()),sysDef->name,ImVec2(0.0f,0.0f),ImVec2(ImGui::GetContentRegionAvail().x-sideButtonSize,0),false);
        ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x-sideButtonSize,1.0f));
        // action buttons
        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_CLONE "##SysDup")) {
          if (!e->duplicateSystem(i,sysDupCloneChannels,sysDupEnd)) {
            showError(fmt::sprintf(_("cannot clone chip! (%s)"),e->getLastError()));
          } else {
            if (e->song.autoSystem) {
              autoDetectSystem();
              updateWindowTitle();
            }
            updateROMExportAvail();
            MARK_MODIFIED;
          }
        }
        if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip(_("Clone"));
        }
        ImGui::SameLine();
        ImGui::Button(ICON_FA_EJECT "##SysChange");
        if (ImGui::BeginPopupContextItem("SysPickerC",ImGuiPopupFlags_MouseButtonLeft)) {
          DivSystem picked=systemPicker(false);
          if (picked!=DIV_SYSTEM_NULL) {
            if (e->changeSystem(i,picked,preserveChanPos)) {
              MARK_MODIFIED;
              recalcTimestamps=true;
              if (e->song.autoSystem) {
                autoDetectSystem();
              }
              updateWindowTitle();
              updateROMExportAvail();
            } else {
              showError(fmt::sprintf(_("cannot change chip! (%s)"),e->getLastError()));
            }
            ImGui::CloseCurrentPopup();
          }
          if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            ImGui::CloseCurrentPopup();
          }
          ImGui::EndPopup();
        }
        if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip(_("Change"));
        }
        ImGui::SameLine();
        ImGui::BeginDisabled(e->song.systemLen<=1);
        pushDestColor();
        if (ImGui::Button(ICON_FA_TIMES "##SysRemove")) {
          sysToDelete=i;
          showWarning(_("Are you sure you want to remove this chip?"),GUI_WARN_SYSTEM_DEL);
        }
        popDestColor();
        if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip(_("Remove"));
        }
        ImGui::EndDisabled();

        // channel LEDs and chip config button
        float height=0;
        if (settings.rackShowLEDs) {
          height=drawSystemChannelInfo(sysDef,dispatchOff,ImGui::GetContentRegionAvail().x-(ImGui::CalcTextSize(ICON_FA_CHEVRON_DOWN).x+ImGui::GetStyle().ItemSpacing.x),e->song.systemChans[i]);
        }

        ImGuiID openedID=ImGui::GetID("OpenSysConfig");
        bool opened=openedConfig->GetBool(openedID,false);
        ImGui::SameLine();
        ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign,ImVec2(0.5f,0.5f));
        if (ImGui::Selectable(opened?(ICON_FA_CHEVRON_UP "###OpenThing"):(ICON_FA_CHEVRON_DOWN "###OpenThing"),false,0,ImVec2(0,height))) {
          opened=!opened;
          openedConfig->SetBool(openedID,opened);
        }
        ImGui::PopStyleVar();

        if (opened) {
          sectionBreak(); // PocketTerm: a gap, not a line
          ImGui::Indent();
          if (drawSysConf(i,i,e->song.system[i],e->song.systemFlags[i],e->song.systemChans[i],true)) MARK_MODIFIED
          ImGui::Unindent();
        }
      }
      ImGui::EndChild();
      ImGui::PopID();

      dispatchOff+=e->song.systemChans[i];
    }

    if (e->song.systemLen<DIV_MAX_CHIPS) {
      // adds the chip picked from the list; false if none was picked yet
      auto addPickedChip=[this](DivSystem picked) {
        if (picked==DIV_SYSTEM_NULL) return false;
        if (!e->addSystem(picked)) {
          showError(fmt::sprintf(_("cannot add chip! (%s)"),e->getLastError()));
        } else {
          MARK_MODIFIED;
          recalcTimestamps=true;
        }
        if (e->song.autoSystem) {
          autoDetectSystem();
        }
        updateWindowTitle();
        updateROMExportAvail();
        return true;
      };

      if (settings.pocketTermMode) {
        // PocketTerm: the chip list opens in this window, under the + button,
        // instead of as a pop-up
        if (pocketTermToggleButton(ICON_FA_PLUS "##SysAdd",chipPickerInWindowOpen,ImVec2(0.0f,0.0f))) {
          chipPickerInWindowOpen=!chipPickerInWindowOpen;
          // scroll so the + button is at the top and the list fills the rest
          if (chipPickerInWindowOpen) ImGui::SetScrollFromPosY(ImGui::GetItemRectMin().y-ImGui::GetWindowPos().y,0.0f);
        }
        if (chipPickerInWindowOpen) {
          if (addPickedChip(systemPicker(true)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            chipPickerInWindowOpen=false;
          }
        }
      } else {
        ImGui::Button(ICON_FA_PLUS "##SysAdd");
        if (ImGui::BeginPopupContextItem("SysPickerA",ImGuiPopupFlags_MouseButtonLeft)) {
          if (addPickedChip(systemPicker(false))) {
            ImGui::CloseCurrentPopup();
          }
          if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            ImGui::CloseCurrentPopup();
          }
          ImGui::EndPopup();
        }
      }
    }
    ImGui::PopFont();
  }
  if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows)) curWindow=GUI_WINDOW_SYS_MANAGER;
  ImGui::End();
}
