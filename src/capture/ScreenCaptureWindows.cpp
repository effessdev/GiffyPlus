#include "capture/ScreenCaptureWindows.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace ve {

std::unique_ptr<IScreenCapture> createScreenCapture() {
    return std::make_unique<ScreenCaptureWindows>();
}

ScreenCaptureWindows::ScreenCaptureWindows() = default;
ScreenCaptureWindows::~ScreenCaptureWindows() { stop(); }

bool ScreenCaptureWindows::start() {
    width_ = GetSystemMetrics(SM_CXSCREEN);
    height_ = GetSystemMetrics(SM_CYSCREEN);
    if (width_ <= 0 || height_ <= 0) return false;

    HDC screenDC = GetDC(nullptr);
    HDC memDC = CreateCompatibleDC(screenDC);
    HBITMAP bitmap = CreateCompatibleBitmap(screenDC, width_, height_);
    HGDIOBJ oldBitmap = SelectObject(memDC, bitmap);

    screenDC_ = screenDC;
    memDC_ = memDC;
    bitmap_ = bitmap;
    oldBitmap_ = oldBitmap;
    running_ = true;
    return true;
}

void ScreenCaptureWindows::stop() {
    if (!running_) return;
    SelectObject(static_cast<HDC>(memDC_), static_cast<HGDIOBJ>(oldBitmap_));
    DeleteObject(static_cast<HBITMAP>(bitmap_));
    DeleteDC(static_cast<HDC>(memDC_));
    ReleaseDC(nullptr, static_cast<HDC>(screenDC_));
    screenDC_ = memDC_ = bitmap_ = oldBitmap_ = nullptr;
    running_ = false;
}

bool ScreenCaptureWindows::grabFrame(std::vector<uint8_t>& outRgba, int& outWidth, int& outHeight) {
    if (!running_) return false;

    BitBlt(static_cast<HDC>(memDC_), 0, 0, width_, height_,
           static_cast<HDC>(screenDC_), 0, 0, SRCCOPY | CAPTUREBLT);

    if (captureCursor_) {
        // BitBlt alone doesn't grab the hardware cursor; draw it manually.
        // Using the cursor's reported hotspot-adjusted position would be
        // more accurate than DrawIcon's top-left placement, but this is
        // close enough for a screen recording and keeps this simple.
        CURSORINFO ci{};
        ci.cbSize = sizeof(ci);
        if (GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING)) {
            DrawIcon(static_cast<HDC>(memDC_), ci.ptScreenPos.x, ci.ptScreenPos.y, ci.hCursor);
        }
    }

    BITMAPINFOHEADER bi{};
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = width_;
    bi.biHeight = -height_; // negative = top-down DIB, saves a manual flip
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;

    outRgba.assign(static_cast<size_t>(width_) * height_ * 4, 0);
    int gotLines = GetDIBits(static_cast<HDC>(memDC_), static_cast<HBITMAP>(bitmap_), 0, height_,
                              outRgba.data(), reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS);
    if (gotLines == 0) return false;

    // GDI gives BGRA; swap to RGBA so the rest of the pipeline (which
    // assumes RGBA everywhere, matching AV_PIX_FMT_RGBA) doesn't need a
    // capture-specific special case.
    for (size_t i = 0; i < outRgba.size(); i += 4) {
        std::swap(outRgba[i], outRgba[i + 2]);
    }

    outWidth = width_;
    outHeight = height_;
    return true;
}

} // namespace ve

#endif // _WIN32
