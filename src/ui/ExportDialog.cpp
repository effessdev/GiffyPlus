#include "ui/ExportDialog.h"
#include "app/Application.h"
#include "app/SaveManager.h"
#include <imgui.h>
#include <SDL3/SDL_dialog.h>
#include <cstring>

namespace ve {

namespace {

void onSaveAsChosen(void* userdata, const char* const* filelist, int /*filter*/) {
    auto* app = static_cast<Application*>(userdata);
    if (!filelist || !filelist[0]) return; // user cancelled
    app->beginExport(SaveMode::SaveAs, std::string(filelist[0]));
}

const ExportFormat kAllFormats[] = {
    ExportFormat::WebP, ExportFormat::Gif, ExportFormat::Mp4,
    ExportFormat::Mov,  ExportFormat::Mkv, ExportFormat::WebM,
};

} // namespace

void ExportDialog::draw(Application& app) {
    if (!app.ui().showExportDialog) return;

    ImGui::Begin("Export", &app.ui().showExportDialog);

    ExportSettings& es = app.project().exportSettings();

    if (ImGui::BeginCombo("Format", toDisplayName(es.format))) {
        for (ExportFormat f : kAllFormats) {
            bool isSelected = (f == es.format);
            if (ImGui::Selectable(toDisplayName(f), isSelected)) es.format = f;
            if (isSelected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::InputInt("Width", &es.width);
    ImGui::InputInt("Height", &es.height);
    es.width = std::max(2, es.width);
    es.height = std::max(2, es.height);

    float fps = static_cast<float>(es.fps);
    if (ImGui::InputFloat("FPS", &fps, 1.0f, 5.0f, "%.1f")) es.fps = std::max(1.f, fps);

    ImGui::SliderInt("Quality", &es.quality, 0, 100);
    ImGui::TextDisabled("Higher = better quality / larger file.");

    ImGui::Separator();
    ImGui::Text("Save as:");

    bool busy = app.exportJob().running.load();
    if (busy) ImGui::BeginDisabled();

    if (ImGui::Button("Overwrite source file")) {
        app.beginExport(SaveMode::OverwriteSource, std::nullopt);
    }
    ImGui::SameLine();
    if (ImGui::Button("Save numbered copy")) {
        app.beginExport(SaveMode::NumberedCopy, std::nullopt);
    }

    if (ImGui::Button("Save as...")) {
        SDL_ShowSaveFileDialog(onSaveAsChosen, &app, app.window(), nullptr, 0, nullptr);
    }
    ImGui::SameLine();
    if (!SaveManager::canOverwriteLastSave(app.project())) ImGui::BeginDisabled();
    if (ImGui::Button("Overwrite last save")) {
        app.beginExport(SaveMode::OverwriteLastSave, std::nullopt);
    }
    if (!SaveManager::canOverwriteLastSave(app.project())) ImGui::EndDisabled();

    if (busy) ImGui::EndDisabled();

    if (busy) {
        ImGui::ProgressBar(app.exportJob().progress.load());
        if (ImGui::Button("Cancel export")) app.cancelExport();
    }

    {
        std::lock_guard<std::mutex> lock(app.exportJob().errorMutex);
        if (app.exportJob().errorMessage) {
            ImGui::TextColored({1.f, 0.4f, 0.4f, 1.f}, "%s", app.exportJob().errorMessage->c_str());
        }
    }

    ImGui::End();
}

} // namespace ve
