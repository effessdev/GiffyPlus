#pragma once
#include "capture/ScreenRecorder.h"
#include "media/PreviewPlayer.h"
#include "project/Project.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace ve {

enum class PreviewDragMode { CanvasCrop, ClipTransform };

// Transient, non-serialized UI/session state that UIManager and its
// panels read and mutate each frame. Kept separate from Project
// (which is only the serializable edit itself).
struct UiState {
  double playheadSec = 0.0;
  bool isPlaying = false;
  int selectedClipIndex = -1;
  PreviewDragMode dragMode = PreviewDragMode::ClipTransform;

  bool showFirstRunPrompt = false;
  bool exportPanelCollapsed = false;
  float timelinePxPerSecond = 80.f;
  bool captureCursor = true;

  std::optional<std::string>
      pendingRecordingPath; // awaiting keep/discard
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

// A snapshot of everything a timeline-editing action can change,
// pushed before the action happens so Undo can restore it.
// Deliberately leaves out ExportSettings/EffectSettings - those
// aren't "edits" the way trim/split/reorder/speed/crop/pan/zoom are,
// and the reference UI's Undo button lives in the editing toolbar,
// not the export panel.
struct UndoSnapshot {
  Timeline timeline;
  CanvasSettings canvas;
};

// Owns the SDL/ImGui lifecycle and the editor's live state: the
// Project, the preview renderer, the screen recorder, and any export
// currently in flight. UIManager draws from and mutates this each
// frame; Application itself only does platform plumbing (window,
// renderer, event loop) and the non-UI actions (open file, start/stop
// recording, kick off export, undo, discard).
class Application {
public:
  Application();
  ~Application();

  bool init();
  int run();

  // --- Actions invoked by the UI -----------------------------------
  bool openVideoFile(const std::string &path);
  void addRecordingAsClip(const std::string &path);

  void startRecording();
  void stopRecordingClicked();
  void keepPendingRecording();
  void discardPendingRecording();

  void beginExport(SaveMode mode,
                   const std::optional<std::string> &explicitPath);
  void cancelExport();

  // Single-level-deep undo stack (up to 50 entries) over Timeline +
  // CanvasSettings. Call pushUndoSnapshot() right before a mutating
  // edit begins (on drag/button activation, not every frame of a
  // drag).
  void pushUndoSnapshot();
  bool canUndo() const { return !undoStack_.empty(); }
  void undo();

  // Clears the whole project back to an empty, unsaved state.
  void discardAndStartOver();

  // Opens the OS file manager at the folder containing the originally
  // opened/recorded source file, via SDL_OpenURL (platform-dependent,
  // best-effort).
  void openSourceFolder();

  Project &project() { return project_; }
  UiState &ui() { return ui_; }
  ScreenRecorder &recorder() { return recorder_; }
  ExportJobState &exportJob() { return exportJob_; }

  SDL_Window *window() const { return window_; }
  SDL_Renderer *renderer() const { return renderer_; }
  SDL_Texture *previewTexture() const { return previewTexture_; }

private:
  void shutdown();
  void updatePreviewTexture();
  void processEvent(const SDL_Event &e);
  void handleKeyDown(const SDL_KeyboardEvent &key);
  void advancePlayback(double dtSec);

  // Copies the persisted effect/export preferences from Settings onto
  // project_. Called once on startup (after Settings::load()) and
  // again after discardAndStartOver(), so "start over" clears the
  // timeline but keeps the user's remembered effect/export prefs
  // rather than resetting to EffectSettings/ExportSettings' own
  // compile-time defaults.
  void applyPersistedSettings();

  SDL_Window *window_ = nullptr;
  SDL_Renderer *renderer_ = nullptr;
  SDL_Texture *previewTexture_ = nullptr;
  int previewTexW_ = 0, previewTexH_ = 0;

  Project project_;
  PreviewPlayer preview_;
  ScreenRecorder recorder_;
  UiState ui_;
  ExportJobState exportJob_;
  std::vector<UndoSnapshot> undoStack_;
  std::chrono::steady_clock::time_point lastFrameTime_{};

  bool running_ = false;
  bool wasMinimizedForRecording_ = false;
};

} // namespace ve
