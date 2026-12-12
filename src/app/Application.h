#pragma once
#include "project/Project.h"
#include "media/PreviewPlayer.h"
#include "capture/ScreenRecorder.h"
#include <SDL3/SDL.h>
#include <string>
#include <optional>
#include <thread>
#include <atomic>
#include <mutex>

namespace ve {

enum class PreviewDragMode { CanvasCrop, ClipTransform };

// Transient, non-serialized UI/session state that UIManager and its panels
// read and mutate each frame. Kept separate from Project (which is only
// the serializable edit itself).
struct UiState {
    double playheadSec = 0.0;
    bool isPlaying = false;
    int selectedClipIndex = -1;
    PreviewDragMode dragMode = PreviewDragMode::CanvasCrop;

    bool showExportDialog = false;
    bool showSettingsDialog = false;
    bool showFirstRunPrompt = false;

    std::optional<std::string> pendingRecordingPath; // awaiting keep/discard
};

struct ExportJobState {
    std::atomic<bool> running{false};
    std::atomic<bool> cancelRequested{false};
    std::atomic<float> progress{0.f};
    std::thread thread;
    std::string outputPath;
    std::optional<std::string> errorMessage;
    std::mutex errorMutex;
};

// Owns the SDL/ImGui lifecycle and the editor's live state: the Project,
// the preview renderer, the screen recorder, and any export currently in
// flight. UIManager draws from and mutates this each frame; Application
// itself only does platform plumbing (window, renderer, event loop) and
// the non-UI actions (open file, start/stop recording, kick off export).
class Application {
public:
    Application();
    ~Application();

    bool init();
    int run();

    // --- Actions invoked by the UI -----------------------------------
    bool openVideoFile(const std::string& path);
    void addRecordingAsClip(const std::string& path);

    void startRecording();
    void stopRecordingClicked();
    void keepPendingRecording();
    void discardPendingRecording();

    void beginExport(SaveMode mode, const std::optional<std::string>& explicitPath);
    void cancelExport();

    Project& project() { return project_; }
    UiState& ui() { return ui_; }
    ScreenRecorder& recorder() { return recorder_; }
    ExportJobState& exportJob() { return exportJob_; }

    SDL_Window* window() const { return window_; }
    SDL_Renderer* renderer() const { return renderer_; }
    SDL_Texture* previewTexture() const { return previewTexture_; }

private:
    void shutdown();
    void updatePreviewTexture();
    void processEvent(const SDL_Event& e);

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* previewTexture_ = nullptr;
    int previewTexW_ = 0, previewTexH_ = 0;

    Project project_;
    PreviewPlayer preview_;
    ScreenRecorder recorder_;
    UiState ui_;
    ExportJobState exportJob_;

    bool running_ = false;
    bool wasMinimizedForRecording_ = false;
};

} // namespace ve
