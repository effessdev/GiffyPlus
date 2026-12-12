#include "ui/UIManager.h"
#include "ui/PreviewPanel.h"
#include "ui/TimelinePanel.h"
#include "ui/ExportDialog.h"
#include "app/Application.h"
#include "app/Settings.h"

#include <imgui.h>
#include <SDL3/SDL_dialog.h>

namespace ve {

namespace {

void onOpenVideoChosen(void* userdata, const char* const* filelist, int) {
    auto* app = static_cast<Application*>(userdata);
    if (filelist && filelist[0]) app->openVideoFile(filelist[0]);
}

void onFirstRunFolderChosen(void* userdata, const char* const* filelist, int) {
    auto* app = static_cast<Application*>(userdata);
    if (filelist && filelist[0]) {
        Settings::instance().setRecordingFolder(filelist[0]);
        app->ui().showFirstRunPrompt = false;
    }
}

void onChangeFolderChosen(void* userdata, const char* const* filelist, int) {
    if (filelist && filelist[0]) Settings::instance().setRecordingFolder(filelist[0]);
    (void)userdata;
}

void drawMenuBar(Application& app) {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Open video...")) {
            SDL_ShowOpenFileDialog(onOpenVideoChosen, &app, app.window(), nullptr, 0, nullptr, false);
        }
        if (ImGui::MenuItem("Export...")) app.ui().showExportDialog = true;
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Record")) {
        bool recording = app.recorder().state() == RecorderState::Recording;
        if (!recording) {
            if (ImGui::MenuItem("Start recording", nullptr, false, app.recorder().canRecord())) {
                app.startRecording();
            }
            if (!app.recorder().canRecord()) {
                ImGui::TextDisabled("Not available on this OS build yet.");
            }
        } else {
            if (ImGui::MenuItem("Stop recording")) app.stopRecordingClicked();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Edit")) {
        ImGui::Checkbox("Black sweep intro/outro effect", &app.project().effects().blackSweepEnabled);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Settings")) {
        if (ImGui::MenuItem("Recording folder...")) {
            SDL_ShowOpenFolderDialog(onChangeFolderChosen, &app, app.window(), nullptr, false);
        }
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

void drawRecordingBanner(Application& app) {
    if (app.recorder().state() != RecorderState::Recording) return;

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos({ vp->WorkPos.x, vp->WorkPos.y + 24 });
    ImGui::SetNextWindowBgAlpha(0.9f);
    ImGui::Begin("##recording_banner", nullptr,
                  ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                  ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    ImGui::TextColored({1.f, 0.3f, 0.3f, 1.f}, "RECORDING  %.0fs", app.recorder().elapsedSec());
    ImGui::SameLine();
    if (ImGui::Button("Stop")) app.stopRecordingClicked();
    ImGui::End();
}

void drawPendingRecordingModal(Application& app) {
    if (!app.ui().pendingRecordingPath) return;
    ImGui::OpenPopup("Recording finished");
    if (ImGui::BeginPopupModal("Recording finished", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Saved to:\n%s", app.ui().pendingRecordingPath->c_str());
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

void drawFirstRunModal(Application& app) {
    if (!app.ui().showFirstRunPrompt) return;
    ImGui::OpenPopup("Choose a recordings folder");
    if (ImGui::BeginPopupModal("Choose a recordings folder", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("Pick a folder where screen recordings will be saved. "
                            "You can change this later from Settings.");
        if (ImGui::Button("Choose folder...")) {
            SDL_ShowOpenFolderDialog(onFirstRunFolderChosen, &app, app.window(), nullptr, false);
        }
        ImGui::EndPopup();
    }
}

} // namespace

void UIManager::draw(Application& app) {
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    drawMenuBar(app);
    drawRecordingBanner(app);
    drawPendingRecordingModal(app);
    drawFirstRunModal(app);

    PreviewPanel::draw(app);
    TimelinePanel::draw(app);
    ExportDialog::draw(app);
}

} // namespace ve
