#include "media/PreviewPlayer.h"
#include "media/FrameCompositor.h"

namespace ve {

DecodedFrame PreviewPlayer::renderFrame(double globalTimelineSec,
                                        int previewWidth,
                                        int previewHeight) {
  return compositeFrame(project_, globalTimelineSec, previewWidth,
                        previewHeight, kMaxSourceDecodeWidth);
}

} // namespace ve
