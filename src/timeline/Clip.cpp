#include "timeline/Clip.h"
#include <algorithm>
#include <filesystem>

namespace ve {

uint64_t Clip::sNextId = 1;

Clip::Clip(std::string sourcePath, double sourceDurationSec)
    : id_(sNextId++)
    , sourcePath_(std::move(sourcePath))
    , sourceDurationSec_(sourceDurationSec)
    , inSec_(0.0)
    , outSec_(sourceDurationSec)
{
}

void Clip::setTrim(double inSec, double outSec) {
    inSec = std::clamp(inSec, 0.0, sourceDurationSec_);
    outSec = std::clamp(outSec, 0.0, sourceDurationSec_);
    if (outSec - inSec < 1.0 / 240.0) {
        // Keep at least one frame's worth of material (assuming up to
        // 240fps source); callers should treat smaller requests as no-ops.
        return;
    }
    inSec_ = inSec;
    outSec_ = outSec;
}

void Clip::moveStart(double deltaSec) {
    setTrim(inSec_ + deltaSec, outSec_);
}

void Clip::moveEnd(double deltaSec) {
    setTrim(inSec_, outSec_ + deltaSec);
}

void Clip::setSpeed(double speed) {
    speed_ = std::clamp(speed, 0.1, 8.0);
}

double Clip::timelineDurationSec() const {
    double sourceSpan = outSec_ - inSec_;
    return speed_ > 0.0 ? sourceSpan / speed_ : sourceSpan;
}

Clip Clip::splitAt(double timelineLocalSec) {
    double sourceSplit = inSec_ + timelineLocalSec * speed_;
    sourceSplit = std::clamp(sourceSplit, inSec_, outSec_);

    Clip right = *this;
    right.id_ = sNextId++;
    right.setTrim(sourceSplit, outSec_);

    // `this` becomes the left half.
    setTrim(inSec_, sourceSplit);
    return right;
}

std::string Clip::displayName() const {
    return std::filesystem::path(sourcePath_).filename().string();
}

} // namespace ve
