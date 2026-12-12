#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <memory>
#include <mutex>

extern "C" {
struct AVFormatContext;
struct AVCodecContext;
struct AVFrame;
struct AVPacket;
struct SwsContext;
}

namespace ve {

struct DecodedFrame {
    std::vector<uint8_t> rgba;
    int width = 0;
    int height = 0;
    double presentedTimeSec = 0.0; // the actual source timestamp this frame represents
};

// Wraps one source media file: demuxing (libavformat), video decoding
// (libavcodec) and RGBA conversion (libswscale). Used both by the preview
// (decode-on-demand, scaled down for speed) and by the exporter when it
// needs to re-decode source frames to feed the filter graph.
//
// Not thread-safe across instances sharing state, but a single instance
// serializes its own seeks/decodes via decodeMutex_, since the preview
// thread and a background export could otherwise both touch it.
class MediaSource {
public:
    explicit MediaSource(std::string path);
    ~MediaSource();

    MediaSource(const MediaSource&) = delete;
    MediaSource& operator=(const MediaSource&) = delete;

    bool isOpen() const { return formatCtx_ != nullptr; }
    const std::string& path() const { return path_; }

    double durationSec() const { return durationSec_; }
    int nativeWidth() const { return nativeWidth_; }
    int nativeHeight() const { return nativeHeight_; }
    double frameRate() const { return frameRate_; }

    // Seeks to (at or before) `timeSec` and decodes forward to the first
    // frame at/after it, scaling to `maxDecodeWidth` (preserving aspect,
    // height computed) when >0 - used by the preview to stay cheap; pass 0
    // to decode at native resolution (used by export).
    bool getFrameAtSec(double timeSec, int maxDecodeWidth, DecodedFrame& out);

private:
    bool openFile();
    void closeFile();

    std::string path_;
    AVFormatContext* formatCtx_ = nullptr;
    AVCodecContext* codecCtx_ = nullptr;
    SwsContext* swsCtx_ = nullptr;
    int videoStreamIndex_ = -1;

    double durationSec_ = 0.0;
    int nativeWidth_ = 0;
    int nativeHeight_ = 0;
    double frameRate_ = 30.0;

    double lastSeekTargetSec_ = -1.0;

    std::mutex decodeMutex_;
};

// Simple process-wide cache so the preview doesn't reopen/re-probe a
// source file every time the playhead re-enters a clip that uses it.
class MediaSourceCache {
public:
    static MediaSourceCache& instance();
    std::shared_ptr<MediaSource> get(const std::string& path);
    void clear();

private:
    std::mutex mutex_;
    std::vector<std::shared_ptr<MediaSource>> sources_;
};

} // namespace ve
