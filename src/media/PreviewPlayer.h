#pragma once
#include "media/MediaSource.h"
#include "project/Project.h"

namespace ve {

// Thin wrapper around compositeFrame() that caps source decode
// resolution for speed - see FrameCompositor.h for why preview and
// export share the exact same compositing logic.
class PreviewPlayer {
public:
  explicit PreviewPlayer(Project &project) : project_(project) {}

  DecodedFrame renderFrame(double globalTimelineSec, int previewWidth,
                           int previewHeight);

  static constexpr int kMaxSourceDecodeWidth = 960;

private:
  Project &project_;
};

} // namespace ve
