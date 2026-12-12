#include "timeline/Timeline.h"
#include <algorithm>

namespace ve {

Clip& Timeline::addClip(Clip clip, int atIndex) {
    if (atIndex < 0 || atIndex > static_cast<int>(clips_.size())) {
        clips_.push_back(std::move(clip));
        return clips_.back();
    }
    auto it = clips_.insert(clips_.begin() + atIndex, std::move(clip));
    return *it;
}

void Timeline::removeClip(int index) {
    if (index < 0 || index >= static_cast<int>(clips_.size())) return;
    clips_.erase(clips_.begin() + index);
}

void Timeline::reorder(int fromIndex, int toIndex) {
    if (fromIndex < 0 || fromIndex >= static_cast<int>(clips_.size())) return;
    toIndex = std::clamp(toIndex, 0, static_cast<int>(clips_.size()) - 1);
    if (fromIndex == toIndex) return;

    Clip moved = clips_[fromIndex];
    clips_.erase(clips_.begin() + fromIndex);
    clips_.insert(clips_.begin() + toIndex, std::move(moved));
}

void Timeline::splitAt(double globalTimelineSec) {
    auto cursor = resolve(globalTimelineSec);
    if (!cursor) return;
    // Don't split right at a boundary - nothing meaningful to cut.
    const double kEps = 1.0 / 240.0;
    if (cursor->clipLocalTimelineSec <= kEps ||
        cursor->clipLocalTimelineSec >= clips_[cursor->clipIndex].timelineDurationSec() - kEps) {
        return;
    }

    Clip right = clips_[cursor->clipIndex].splitAt(cursor->clipLocalTimelineSec);
    clips_.insert(clips_.begin() + cursor->clipIndex + 1, std::move(right));
}

double Timeline::totalDurationSec() const {
    double total = 0.0;
    for (const auto& c : clips_) total += c.timelineDurationSec();
    return total;
}

double Timeline::clipStartSec(int index) const {
    double t = 0.0;
    for (int i = 0; i < index && i < static_cast<int>(clips_.size()); ++i) {
        t += clips_[i].timelineDurationSec();
    }
    return t;
}

std::optional<TimelineCursor> Timeline::resolve(double globalTimelineSec) const {
    if (clips_.empty() || globalTimelineSec < 0.0) return std::nullopt;

    double t = globalTimelineSec;
    for (int i = 0; i < static_cast<int>(clips_.size()); ++i) {
        const Clip& c = clips_[i];
        double dur = c.timelineDurationSec();
        if (t < dur || i == static_cast<int>(clips_.size()) - 1) {
            TimelineCursor cursor;
            cursor.clipIndex = i;
            cursor.clip = &c;
            cursor.clipLocalTimelineSec = std::clamp(t, 0.0, dur);
            cursor.sourceTimeSec = c.sourceInSec() + cursor.clipLocalTimelineSec * c.speed();
            return cursor;
        }
        t -= dur;
    }
    return std::nullopt;
}

} // namespace ve
