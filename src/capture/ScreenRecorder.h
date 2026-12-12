#pragma once
#include "capture/IScreenCapture.h"
#include <thread>
#include <atomic>
#include <string>
#include <optional>
#include <chrono>

namespace ve {

enum class RecorderState { Idle, Recording, Stopped };

// Owns the record -> minimize -> stop -> keep/discard lifecycle (spec
// item 2). Captures frames on a background thread into an H.264/MP4 file
// in the user's configured recording folder (Settings::recordingFolder);
// the *final* export format (WebP/GIF/MP4/...) is a separate, later step
// once the recording is opened into the editor as a normal source clip.
class ScreenRecorder {
public:
    ScreenRecorder();
    ~ScreenRecorder();

    bool canRecord() const { return capture_ && capture_->isAvailable(); }

    void setCaptureCursor(bool enabled) { if (capture_) capture_->setCaptureCursor(enabled); }

    // Starts capturing in the background at `fps`. The caller (UI) is
    // responsible for actually minimizing the window right after this
    // returns true.
    bool start(double fps = 30.0);

    // Stops capturing and finalizes the file. Returns the path to the
    // recorded file on success (caller then prompts keep/discard), or
    // nullopt on failure.
    std::optional<std::string> stop();

    RecorderState state() const { return state_.load(); }
    double elapsedSec() const;

    // Deletes a previously finished recording the user chose to discard.
    static void discard(const std::string& path);

private:
    void captureLoop(double fps);

    std::unique_ptr<IScreenCapture> capture_;
    std::thread thread_;
    std::atomic<RecorderState> state_{RecorderState::Idle};
    std::atomic<bool> stopRequested_{false};
    std::string outputPath_;
    std::chrono::steady_clock::time_point startTime_{};
};

} // namespace ve
