#include "capture/ScreenCaptureStub.h"

#if !defined(_WIN32)
namespace ve {
std::unique_ptr<IScreenCapture> createScreenCapture() {
    return std::make_unique<ScreenCaptureStub>();
}
} // namespace ve
#endif
