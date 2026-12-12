#pragma once
#include <vector>
#include <cstdint>
#include <memory>
#include <string>

namespace ve {

// Platform screen-grab abstraction. Implementations just need to produce
// BGRA/RGBA frames of the chosen display on demand; ScreenRecorder handles
// turning those into an encoded video file.
class IScreenCapture {
public:
    virtual ~IScreenCapture() = default;

    // True if this backend is actually implemented/usable on the running
    // platform. The stub backend (Linux/macOS, for now) returns false so
    // the UI can show "not implemented on this OS yet" instead of a
    // recorder that silently produces nothing.
    virtual bool isAvailable() const = 0;

    virtual bool start() = 0;
    virtual void stop() = 0;

    // Whether the next start()/grabFrame() should draw the system cursor
    // into the captured frame. Default no-op for backends that don't
    // support it yet; call before start().
    virtual void setCaptureCursor(bool enabled) { (void)enabled; }

    // Blocking-ish single grab of the current screen contents. Returns
    // false if a frame isn't ready / capture isn't running.
    virtual bool grabFrame(std::vector<uint8_t>& outRgba, int& outWidth, int& outHeight) = 0;
};

// Returns the best capture backend for the current OS. Never null - on
// platforms without a real backend yet, returns a stub whose
// isAvailable() is false.
std::unique_ptr<IScreenCapture> createScreenCapture();

} // namespace ve
