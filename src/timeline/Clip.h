#pragma once
#include <string>
#include <cstdint>

namespace ve {

// Normalized (0..1) crop box relative to the *source* frame of a clip, or
// relative to the canvas when used for the project-wide canvas crop.
struct NormRect {
    float x = 0.f, y = 0.f, w = 1.f, h = 1.f;

    bool isDegenerate() const { return w <= 0.001f || h <= 0.001f; }
};

// Per-clip visual transform: where the clip's (already cropped) image sits
// inside the canvas. pan is in canvas-normalized units, zoom is a multiplier
// applied around the clip's own center.
struct Transform {
    NormRect sourceCrop;   // crop box within the clip's own source frame
    float zoom = 1.0f;     // 1.0 = fits canvas per sourceCrop, >1 = zoomed in
    float panX = 0.0f;     // -1..1, fraction of canvas width
    float panY = 0.0f;     // -1..1, fraction of canvas height
};

// A Clip is a *reference* into a source media file: an in/out range, a
// playback speed, and a transform. The source file is never modified -
// all editing operations here only change these numbers, which is what
// makes the editor non-destructive.
class Clip {
public:
    Clip() = default;
    Clip(std::string sourcePath, double sourceDurationSec);

    const std::string& sourcePath() const { return sourcePath_; }
    double sourceDurationSec() const { return sourceDurationSec_; }

    double sourceInSec()  const { return inSec_; }
    double sourceOutSec() const { return outSec_; }
    // Clamped to [0, sourceDurationSec_] with inSec_ < outSec_.
    void setTrim(double inSec, double outSec);
    void moveStart(double deltaSec); // drag left trim handle
    void moveEnd(double deltaSec);   // drag right trim handle

    double speed() const { return speed_; }
    void setSpeed(double speed); // clamped to [0.1, 8.0]

    // How long this clip occupies on the timeline, i.e. (out-in)/speed.
    double timelineDurationSec() const;

    // Splits the clip at `timelineLocalSec` (0..timelineDurationSec()).
    // `this` keeps becomes the left half (in..splitPoint); the returned
    // Clip is the right half (splitPoint..out), carrying over speed and
    // transform unchanged.
    Clip splitAt(double timelineLocalSec);

    Transform& transform() { return transform_; }
    const Transform& transform() const { return transform_; }

    uint64_t id() const { return id_; }

    std::string displayName() const;

private:
    static uint64_t sNextId;
    uint64_t id_ = 0;
    std::string sourcePath_;
    double sourceDurationSec_ = 0.0;
    double inSec_ = 0.0;
    double outSec_ = 0.0;
    double speed_ = 1.0;
    Transform transform_;
};

} // namespace ve
