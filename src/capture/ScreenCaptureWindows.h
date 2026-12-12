#pragma once
#include "capture/IScreenCapture.h"

#if defined(_WIN32)

namespace ve {

// GDI BitBlt-based capture of the primary display. Simple and dependency-
// free, which is why it's the first real backend, but it is CPU-bound and
// doesn't capture hardware-overlaid content (e.g. some video players,
// some games) - a DXGI Desktop Duplication backend would be the proper
// follow-up (see README).
class ScreenCaptureWindows : public IScreenCapture {
public:
    ScreenCaptureWindows();
    ~ScreenCaptureWindows() override;

    bool isAvailable() const override { return true; }
    bool start() override;
    void stop() override;
    bool grabFrame(std::vector<uint8_t>& outRgba, int& outWidth, int& outHeight) override;

private:
    void* screenDC_ = nullptr; // HDC
    void* memDC_ = nullptr;    // HDC
    void* bitmap_ = nullptr;   // HBITMAP
    void* oldBitmap_ = nullptr;
    int width_ = 0;
    int height_ = 0;
    bool running_ = false;
};

} // namespace ve

#endif // _WIN32
