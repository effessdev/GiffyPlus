#include "ui/ExportDialog.h"
#include "app/Application.h"
#include "app/SaveManager.h"
#include "app/Settings.h"
#include <SDL3/SDL_dialog.h>
#include <algorithm>
#include <cmath>
#include <imgui.h>

namespace ve {

namespace {

void onSaveAsChosen(void *userdata, const char *const *filelist,
                    int) {
  auto *app = static_cast<Application *>(userdata);
  if (!filelist || !filelist[0])
    return; // user cancelled
  app->beginExport(SaveMode::SaveAs, std::string(filelist[0]));
}

const ExportFormat kAllFormats[] = {
    ExportFormat::WebP, ExportFormat::Gif, ExportFormat::Mp4,
    ExportFormat::Mov,  ExportFormat::Mkv, ExportFormat::WebM,
};

} // namespace

void ExportDialog::draw(Application &app) {
  UiState &ui = app.ui();

  ImGui::TextUnformatted("Export");
  ImGui::SameLine(ImGui::GetContentRegionAvail().x - 4.f +
                  ImGui::GetCursorPosX());
  if (ImGui::ArrowButton("##collapse_export", ui.exportPanelCollapsed
                                                  ? ImGuiDir_Left
                                                  : ImGuiDir_Right)) {
    ui.exportPanelCollapsed = !ui.exportPanelCollapsed;
  }
  if (ui.exportPanelCollapsed)
    return; // UIManager keeps the sidebar narrow; just the arrow
            // shows

  ImGui::Separator();

  ExportSettings &es = app.project().exportSettings();
  const CanvasSettings &canvas = app.project().canvas();

  ImGui::SetNextItemWidth(-1);
  if (ImGui::BeginCombo("##format", toDisplayName(es.format))) {
    for (ExportFormat f : kAllFormats) {
      bool isSelected = (f == es.format);
      if (ImGui::Selectable(toDisplayName(f), isSelected)) {
        es.format = f;
        Settings::instance().setExportFormat(es.format);
      }
      if (isSelected)
        ImGui::SetItemDefaultFocus();
    }
    ImGui::EndCombo();
  }

  ImGui::Dummy(ImVec2(0, 4));
  ImGui::Text("Framerate: %d fps",
              static_cast<int>(std::lround(es.fps)));
  float fps = static_cast<float>(es.fps);
  ImGui::SetNextItemWidth(-1);
  if (ImGui::SliderFloat("##fps", &fps, 1.f, 60.f, "")) {
    es.fps = std::max(1.f, fps);
    Settings::instance().setExportFps(es.fps);
  }

  ImGui::Dummy(ImVec2(0, 4));
  float scalePct = canvas.width > 0 ? static_cast<float>(es.width) /
                                          canvas.width * 100.f
                                    : 100.f;
  ImGui::Text("Resolution: %d%%  (%dx%d)",
              static_cast<int>(std::lround(scalePct)), es.width,
              es.height);
  ImGui::SetNextItemWidth(-1);
  if (ImGui::SliderFloat("##res", &scalePct, 10.f, 100.f, "")) {
    es.width = std::max(2, static_cast<int>(std::lround(
                               canvas.width * scalePct / 100.f)));
    es.height = std::max(2, static_cast<int>(std::lround(
                                canvas.height * scalePct / 100.f)));
    Settings::instance().setExportResolution(es.width, es.height);
  }

  ImGui::Dummy(ImVec2(0, 4));
  ImGui::Text("Quality: %d", es.quality);
  ImGui::SetNextItemWidth(-1);
  if (ImGui::SliderInt("##quality", &es.quality, 0, 100, "")) {
    Settings::instance().setExportQuality(es.quality);
  }

  double total = app.project().timeline().totalDurationSec();
  int frames = static_cast<int>(std::llround(total * es.fps));
  ImGui::Dummy(ImVec2(0, 2));
  ImGui::TextDisabled("%.1fs -> ~%d frames", total, frames);

  ImGui::Dummy(ImVec2(0, 8));
  ImGui::Separator();
  ImGui::Dummy(ImVec2(0, 4));

  bool busy = app.exportJob().running.load();
  bool hasSource = app.project().sourceFilePath().has_value();
  bool canOverwriteLast =
      SaveManager::canOverwriteLastSave(app.project());

  if (busy)
    ImGui::BeginDisabled();

  if (!hasSource)
    ImGui::BeginDisabled();
  if (ImGui::Button("Overwrite Existing File", ImVec2(-1, 0))) {
    app.beginExport(SaveMode::OverwriteSource, std::nullopt);
  }
  if (ImGui::Button("Save a Numbered Copy", ImVec2(-1, 0))) {
    app.beginExport(SaveMode::NumberedCopy, std::nullopt);
  }
  if (!hasSource)
    ImGui::EndDisabled();

  if (ImGui::Button("Save To...", ImVec2(-1, 0))) {
    SDL_ShowSaveFileDialog(onSaveAsChosen, &app, app.window(),
                           nullptr, 0, nullptr);
  }

  if (!canOverwriteLast)
    ImGui::BeginDisabled();
  if (ImGui::Button("Overwrite Last Save", ImVec2(-1, 0))) {
    app.beginExport(SaveMode::OverwriteLastSave, std::nullopt);
  }
  if (!canOverwriteLast)
    ImGui::EndDisabled();

  if (busy)
    ImGui::EndDisabled();

  if (busy) {
    ImGui::Dummy(ImVec2(0, 6));
    ImGui::ProgressBar(app.exportJob().progress.load(),
                       ImVec2(-1, 0));
    if (ImGui::Button("Cancel export", ImVec2(-1, 0)))
      app.cancelExport();
  }

  {
    std::lock_guard<std::mutex> lock(app.exportJob().errorMutex);
    if (app.exportJob().errorMessage) {
      ImGui::Dummy(ImVec2(0, 4));
      ImGui::PushTextWrapPos(ImGui::GetCursorPosX() +
                             ImGui::GetContentRegionAvail().x);
      ImGui::TextColored({1.f, 0.45f, 0.45f, 1.f}, "%s",
                         app.exportJob().errorMessage->c_str());
      ImGui::PopTextWrapPos();
    }
  }

  ImGui::Dummy(ImVec2(0, 10));
  ImGui::Separator();
  ImGui::Dummy(ImVec2(0, 4));

  if (!hasSource)
    ImGui::BeginDisabled();
  if (ImGui::Button("Open Video Source Folder", ImVec2(-1, 0)))
    app.openSourceFolder();
  if (!hasSource)
    ImGui::EndDisabled();

  if (ImGui::Button("Discard and Start Over", ImVec2(-1, 0))) {
    ImGui::OpenPopup("confirm_discard");
  }
  if (ImGui::BeginPopupModal("confirm_discard", nullptr,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextUnformatted(
        "Discard the current project and start over?");
    ImGui::TextDisabled("This clears the timeline; it does not touch "
                        "any file already saved to disk.");
    ImGui::Dummy(ImVec2(0, 8));
    if (ImGui::Button("Discard", ImVec2(120, 0))) {
      app.discardAndStartOver();
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0)))
      ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
  }
}

} // namespace ve
