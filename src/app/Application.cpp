#include "app/Application.h"
#include "app/Settings.h"
#include "app/SaveManager.h"
#include "export/Exporter.h"
#include "media/MediaSource.h"
#include "ui/UIManager.h"
#include "ui/Theme.h"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <filesystem>

namespace fs = std::filesystem;

namespace ve {

Application::Application() : preview_(project_) {}

Application::~Application() { shutdown(); }

bool Application::init() {
    if (!SDL_Init(SDL_INIT_VIDEO)) return false;

    window_ = SDL_CreateWindow("Video Editor", 1440, 900,
                                SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window_) return false;

    renderer_ = SDL_CreateRenderer(window_, nullptr);
    if (!renderer_) return false;
    SDL_SetRenderVSync(renderer_, 1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
#ifdef IMGUI_HAS_DOCK
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#endif
    ImGui::StyleColorsDark();
    applyTheme();

    ImGui_ImplSDL3_InitForSDLRenderer(window_, renderer_);
    ImGui_ImplSDLRenderer3_Init(renderer_);

    Settings::instance().load();
    if (!Settings::instance().hasRecordingFolder()) {
        ui_.showFirstRunPrompt = true;
    }

    lastFrameTime_ = std::chrono::steady_clock::now();
    running_ = true;
    return true;
}

void Application::shutdown() {
    if (exportJob_.thread.joinable()) {
        exportJob_.cancelRequested = true;
        exportJob_.thread.join();
    }
    if (previewTexture_) SDL_DestroyTexture(previewTexture_);

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    SDL_Quit();
}

void Application::processEvent(const SDL_Event& e) {
    ImGui_ImplSDL3_ProcessEvent(&e);
    if (e.type == SDL_EVENT_QUIT) running_ = false;
    if (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) running_ = false;
}

void Application::advancePlayback(double dtSec) {
    if (!ui_.isPlaying) return;
    double total = project_.timeline().totalDurationSec();
    ui_.playheadSec += dtSec;
    if (ui_.playheadSec >= total) {
        ui_.playheadSec = total;
        ui_.isPlaying = false;
    }
}

int Application::run() {
    while (running_) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) processEvent(e);

        auto now = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(now - lastFrameTime_).count();
        lastFrameTime_ = now;
        advancePlayback(dt);

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        updatePreviewTexture();
        UIManager::draw(*this);

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer_, 25, 25, 28, 255);
        SDL_RenderClear(renderer_);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer_);
        SDL_RenderPresent(renderer_);
    }
    return 0;
}

void Application::updatePreviewTexture() {
    constexpr int kPreviewW = 480, kPreviewH = 270;
    DecodedFrame frame = preview_.renderFrame(ui_.playheadSec, kPreviewW, kPreviewH);

    if (!previewTexture_ || previewTexW_ != frame.width || previewTexH_ != frame.height) {
        if (previewTexture_) SDL_DestroyTexture(previewTexture_);
        previewTexture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32,
                                             SDL_TEXTUREACCESS_STREAMING, frame.width, frame.height);
        previewTexW_ = frame.width;
        previewTexH_ = frame.height;
    }
    SDL_UpdateTexture(previewTexture_, nullptr, frame.rgba.data(), frame.width * 4);
}

bool Application::openVideoFile(const std::string& path) {
    auto src = MediaSourceCache::instance().get(path);
    if (!src->isOpen()) return false;

    pushUndoSnapshot();

    bool wasEmpty = project_.timeline().clips().empty();
    project_.timeline().addClip(Clip(path, src->durationSec()));
    if (wasEmpty) {
        project_.setSourceFilePath(path);
        project_.canvas().width = src->nativeWidth() > 0 ? src->nativeWidth() : 1920;
        project_.canvas().height = src->nativeHeight() > 0 ? src->nativeHeight() : 1080;
        project_.exportSettings().width = project_.canvas().width;
        project_.exportSettings().height = project_.canvas().height;
    }
    project_.dirty = true;
    return true;
}

void Application::addRecordingAsClip(const std::string& path) {
    openVideoFile(path);
}

void Application::startRecording() {
    if (!recorder_.canRecord()) return;
    recorder_.setCaptureCursor(ui_.captureCursor);
    if (recorder_.start(30.0)) {
        wasMinimizedForRecording_ = true;
        SDL_MinimizeWindow(window_);
    }
}

void Application::stopRecordingClicked() {
    auto path = recorder_.stop();
    if (path) ui_.pendingRecordingPath = *path;
    wasMinimizedForRecording_ = false;
}

void Application::keepPendingRecording() {
    if (!ui_.pendingRecordingPath) return;
    addRecordingAsClip(*ui_.pendingRecordingPath);
    ui_.pendingRecordingPath.reset();
}

void Application::discardPendingRecording() {
    if (!ui_.pendingRecordingPath) return;
    ScreenRecorder::discard(*ui_.pendingRecordingPath);
    ui_.pendingRecordingPath.reset();
}

void Application::beginExport(SaveMode mode, const std::optional<std::string>& explicitPath) {
    if (exportJob_.running.load()) return;
    if (exportJob_.thread.joinable()) exportJob_.thread.join();

    auto resolved = SaveManager::resolvePath(project_, mode, explicitPath);
    if (!resolved) {
        std::lock_guard<std::mutex> lock(exportJob_.errorMutex);
        exportJob_.errorMessage = "Could not determine an output path for this save mode.";
        return;
    }

    exportJob_.outputPath = *resolved;
    exportJob_.progress = 0.f;
    exportJob_.cancelRequested = false;
    exportJob_.running = true;
    {
        std::lock_guard<std::mutex> lock(exportJob_.errorMutex);
        exportJob_.errorMessage.reset();
    }

    exportJob_.thread = std::thread([this]() {
        auto result = Exporter::run(
            project_, exportJob_.outputPath,
            [this](float p) { exportJob_.progress = p; },
            &exportJob_.cancelRequested);

        if (result.success) {
            project_.setLastSavePath(exportJob_.outputPath);
            project_.dirty = false;
        } else {
            std::lock_guard<std::mutex> lock(exportJob_.errorMutex);
            exportJob_.errorMessage = result.errorMessage;
        }
        exportJob_.running = false;
    });
}

void Application::cancelExport() {
    exportJob_.cancelRequested = true;
}

void Application::pushUndoSnapshot() {
    constexpr size_t kMaxUndoDepth = 50;
    if (undoStack_.size() >= kMaxUndoDepth) undoStack_.erase(undoStack_.begin());
    undoStack_.push_back(UndoSnapshot{ project_.timeline(), project_.canvas() });
}

void Application::undo() {
    if (undoStack_.empty()) return;
    UndoSnapshot snap = std::move(undoStack_.back());
    undoStack_.pop_back();
    project_.timeline() = std::move(snap.timeline);
    project_.canvas() = snap.canvas;
    ui_.selectedClipIndex = -1;
    project_.dirty = true;
}

void Application::discardAndStartOver() {
    if (exportJob_.running.load()) return; // don't yank the project out from under an export
    project_ = Project{};
    ui_ = UiState{};
    undoStack_.clear();
}

void Application::openSourceFolder() {
    if (!project_.sourceFilePath()) return;
    fs::path p(*project_.sourceFilePath());
    std::string uri = "file:///" + p.parent_path().generic_string();
    SDL_OpenURL(uri.c_str());
}

} // namespace ve
