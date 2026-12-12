#pragma once
#include "timeline/Clip.h"
#include <vector>
#include <optional>

namespace ve {

// Resolves a point on the (global, post-speed) timeline down to a source
// file + a precise timestamp to decode. Returned by Timeline::resolve().
struct TimelineCursor {
    int clipIndex = -1;
    const Clip* clip = nullptr;
    double clipLocalTimelineSec = 0.0; // 0..clip->timelineDurationSec()
    double sourceTimeSec = 0.0;        // the exact timestamp to seek/decode
};

// Owns the ordered list of clips that make up the edited sequence. All
// operations here are non-destructive: they only edit in/out points,
// order, speed and transform - never the underlying media files.
class Timeline {
public:
    std::vector<Clip>& clips() { return clips_; }
    const std::vector<Clip>& clips() const { return clips_; }

    Clip& addClip(Clip clip, int atIndex = -1);
    void removeClip(int index);
    void reorder(int fromIndex, int toIndex);
    void moveClip(int index, int newIndex) { reorder(index, newIndex); }

    // Splits the clip containing `globalTimelineSec`, inserting the new
    // right-hand clip immediately after it. No-op if the point falls on a
    // clip boundary (nothing to split) or out of range.
    void splitAt(double globalTimelineSec);

    double totalDurationSec() const;

    // Maps a point on the overall (post-speed) timeline to the clip that
    // plays at that instant and the exact source timestamp to show, which
    // is what keeps the preview accurate about speed/order/trims.
    std::optional<TimelineCursor> resolve(double globalTimelineSec) const;

    // Start (on the global timeline) of the clip at `index`.
    double clipStartSec(int index) const;

private:
    std::vector<Clip> clips_;
};

} // namespace ve
