#include "ui/UIManager.h"
#include "app/Application.h"
#include "app/Settings.h"
#include "ui/ExportDialog.h"
#include "ui/PreviewPanel.h"
#include "ui/TimelinePanel.h"
#include "ui/WelcomeView.h"

#include <SDL3/SDL_dialog.h>
#include <algorithm>
#include <imgui.h>

namespace ve {

namespace {

constexpr float kExportPanelWidthExpanded = 300.f;
constexpr float kExportPanelWidthCollapsed = 34.f;
constexpr float kBottomHeight = 160.f; // Guessed height
constexpr float kGutter = 10.f;

void onOpenVideoChosen(void *userdata, const char *const *filelist,
                       int) {
  auto *app = static_cast<Application *>(userdata);
  if (filelist && filelist[0])
    app->openVideoFile(filelist[0]);
}

void onFirstRunFolderChosen(void *userdata,
                            const char *const *filelist, int) {
  auto *app = static_cast<Application *>(userdata);
  if (filelist && filelist[0]) {
    Settings::instance().setRecordingFolder(filelist[0]);
    app->ui().showFirstRunPrompt = false;
  }
}

void onChangeFolderChosen(void *, const char *const *filelist, int) {
  if (filelist && filelist[0])
    Settings::instance().setRecordingFolder(filelist[0]);
}

void drawMenuBar(Application &app) {
  if (!ImGui::BeginMenuBar())
    return;

  if (ImGui::BeginMenu("File")) {
    if (ImGui::MenuItem("Open video...", "Ctrl+O")) {
      SDL_ShowOpenFileDialog(onOpenVideoChosen, &app, app.window(),
                             nullptr, 0, nullptr, false);
    }
    if (ImGui::MenuItem("Export...", "Ctrl+E"))
      app.ui().exportPanelCollapsed = false;
    ImGui::EndMenu();
  }

  if (ImGui::BeginMenu("Record")) {
    bool recording =
        app.recorder().state() == RecorderState::Recording;
    if (!recording) {
      if (ImGui::MenuItem("Start recording", nullptr, false,
                          app.recorder().canRecord())) {
        app.startRecording();
      }
      if (!app.recorder().canRecord()) {
        ImGui::TextDisabled("Not available on this OS build yet.");
      }
      ImGui::MenuItem("Capture cursor", nullptr,
                      &app.ui().captureCursor);
    } else {
      if (ImGui::MenuItem("Stop recording"))
        app.stopRecordingClicked();
    }
    ImGui::EndMenu();
  }

  if (ImGui::BeginMenu("Edit")) {
    EffectSettings &fx = app.project().effects();
    if (ImGui::Checkbox("Black sweep intro/outro effect",
                        &fx.blackSweepEnabled)) {
      Settings::instance().setBlackSweepEnabled(fx.blackSweepEnabled);
    }

    ImGui::TextUnformatted("Black sweep duration:");
    ImGui::SetNextItemWidth(160);
    float sweepSec = static_cast<float>(fx.sweepDurationSec);
    if (!fx.blackSweepEnabled)
      ImGui::BeginDisabled();
    if (ImGui::SliderFloat("##sweep_duration", &sweepSec, 0.1f, 5.0f,
                           "%.2fs")) {
      fx.sweepDurationSec = sweepSec;
      Settings::instance().setSweepDurationSec(fx.sweepDurationSec);
    }
    if (!fx.blackSweepEnabled)
      ImGui::EndDisabled();

    ImGui::Separator();

    auto &clips = app.project().timeline().clips();
    int selIdx = app.ui().selectedClipIndex;
    bool hasSel =
        selIdx >= 0 && selIdx < static_cast<int>(clips.size());

    ImGui::TextUnformatted("Selected clip speed:");
    ImGui::SetNextItemWidth(160);
    float speed =
        hasSel ? static_cast<float>(clips[selIdx].speed()) : 1.0f;
    if (!hasSel)
      ImGui::BeginDisabled();
    bool changed = ImGui::SliderFloat("##edit_menu_speed", &speed,
                                      0.1f, 8.0f, "%.2fx");
    if (ImGui::IsItemActivated() && hasSel)
      app.pushUndoSnapshot();
    if (changed && hasSel)
      clips[selIdx].setSpeed(speed);
    if (!hasSel)
      ImGui::EndDisabled();

    ImGui::Separator();
    if (!app.canUndo())
      ImGui::BeginDisabled();
    if (ImGui::MenuItem("Undo", "Ctrl+Z"))
      app.undo();
    if (!app.canUndo())
      ImGui::EndDisabled();
    ImGui::EndMenu();
  }

  if (ImGui::BeginMenu("Settings")) {
    if (ImGui::MenuItem("Recording folder...")) {
      SDL_ShowOpenFolderDialog(onChangeFolderChosen, &app,
                               app.window(), nullptr, false);
    }
    ImGui::EndMenu();
  }

  ImGui::EndMenuBar();
}

void drawRecordingBanner(Application &app) {
  if (app.recorder().state() != RecorderState::Recording)
    return;

  ImGuiViewport *vp = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(
      {vp->WorkPos.x + vp->WorkSize.x * 0.5f - 90.f,
       vp->WorkPos.y + 46.f});
  ImGui::SetNextWindowBgAlpha(0.92f);
  ImGui::Begin("##recording_banner", nullptr,
               ImGuiWindowFlags_NoDecoration |
                   ImGuiWindowFlags_AlwaysAutoResize |
                   ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoFocusOnAppearing);
  ImGui::TextColored({1.f, 0.35f, 0.35f, 1.f}, "RECORDING  %.0fs",
                     app.recorder().elapsedSec());
  ImGui::SameLine();
  if (ImGui::Button("Stop"))
    app.stopRecordingClicked();
  ImGui::End();
}

void drawPendingRecordingModal(Application &app) {
  if (!app.ui().pendingRecordingPath)
    return;
  ImGui::OpenPopup("Recording finished");
  if (ImGui::BeginPopupModal("Recording finished", nullptr,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::Text("Saved to:\n%s",
                app.ui().pendingRecordingPath->c_str());
    ImGui::Separator();
    if (ImGui::Button("Open in editor")) {
      app.keepPendingRecording();
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Discard")) {
      app.discardPendingRecording();
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }
}

void drawFirstRunModal(Application &app) {
  if (!app.ui().showFirstRunPrompt)
    return;
  ImGui::OpenPopup("Choose a recordings folder");
  if (ImGui::BeginPopupModal("Choose a recordings folder", nullptr,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextWrapped(
        "Pick a folder where screen recordings will be saved. "
        "You can change this later from Settings.");
    if (ImGui::Button("Choose folder...")) {
      SDL_ShowOpenFolderDialog(onFirstRunFolderChosen, &app,
                               app.window(), nullptr, false);
    }
    ImGui::EndPopup();
  }
}

} // namespace

void UIManager::draw(Application &app) {
  ImGuiViewport *vp = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(vp->WorkPos);
  ImGui::SetNextWindowSize(vp->WorkSize);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                      ImVec2(kGutter, kGutter));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);

  ImGuiWindowFlags rootFlags =
      ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoScrollbar |
      ImGuiWindowFlags_NoScrollWithMouse |
      ImGuiWindowFlags_NoBringToFrontOnFocus |
      ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar;
  ImGui::Begin("##root", nullptr, rootFlags);
  ImGui::PopStyleVar(2);

  drawMenuBar(app);
  drawRecordingBanner(app);
  drawPendingRecordingModal(app);
  drawFirstRunModal(app);

  bool hasClips = !app.project().timeline().clips().empty();
  float exportWidth = app.ui().exportPanelCollapsed
                          ? kExportPanelWidthCollapsed
                          : kExportPanelWidthExpanded;

  ImVec2 avail = ImGui::GetContentRegionAvail();
  float centerWidth =
      std::max(100.f, avail.x - exportWidth - kGutter);
  float centerHeight =
      std::max(100.f, avail.y - kBottomHeight - kGutter);

  ImGui::BeginChild("##center", ImVec2(centerWidth, centerHeight),
                    false, ImGuiWindowFlags_NoScrollbar);
  if (hasClips)
    PreviewPanel::draw(app);
  else
    WelcomeView::draw(app);
  ImGui::EndChild();

  ImGui::SameLine(0.f, kGutter);
  ImGui::BeginChild("##export_panel",
                    ImVec2(exportWidth, centerHeight), true);
  ExportDialog::draw(app);
  ImGui::EndChild();

  ImGui::BeginChild("##bottom", ImVec2(avail.x, kBottomHeight), true);
  TimelinePanel::draw(app);
  ImGui::EndChild();

  ImGui::End();
}

} // namespace ve
