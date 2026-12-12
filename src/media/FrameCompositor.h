#pragma once
#include "media/MediaSource.h"
#include "project/Project.h"

namespace ve {

// The single piece of code that turns (Project, point-in-time) into a
// finished RGBA frame: resolves the timeline, decodes the right
// source frame, applies the clip's crop/zoom/pan, applies the canvas
// crop box, and applies the black-sweep effect. Both PreviewPlayer
// (lower-res, for on-screen playback) and Exporter (full-res, for the
// actual render) call this exact function, which is what guarantees
// the preview is accurate about speed/order/trims/effect timing even
// though its resolution is intentionally capped.
DecodedFrame compositeFrame(Project &project,
                            double globalTimelineSec, int outWidth,
                            int outHeight, int maxSourceDecodeWidth);

} // namespace ve
