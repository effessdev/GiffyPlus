#pragma once
#include "capture/IScreenCapture.h"

namespace ve {

// Placeholder backend for platforms without a real capture
// implementation yet (Linux/macOS as of now - see README "Known rough
// edges" / "Roadmap"). Linux ideally wants a PipeWire
// (xdg-desktop-portal) path for Wayland plus an X11/XShm fallback;
// macOS wants ScreenCaptureKit. Both are a real chunk of
// platform-specific work, intentionally deferred.
class ScreenCaptureStub : public IScreenCapture {
public:
  bool isAvailable() const override { return false; }
  bool start() override { return false; }
  void stop() override {}
  bool grabFrame(std::vector<uint8_t> &, int &, int &) override {
    return false;
  }
};

} // namespace ve
