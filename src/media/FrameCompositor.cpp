#include "media/FrameCompositor.h"
#include "effects/BlackSweepEffect.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace ve {

namespace {

void blitTransformed(const DecodedFrame &src, const Transform &xf,
                     std::vector<uint8_t> &dst, int dstW, int dstH) {
  if (src.width <= 0 || src.height <= 0)
    return;

  NormRect crop = xf.sourceCrop;
  if (crop.isDegenerate())
    crop = NormRect{0, 0, 1, 1};

  float destW = dstW / std::max(0.01f, xf.zoom);
  float destH = dstH / std::max(0.01f, xf.zoom);
  float destX = (dstW - destW) * 0.5f + xf.panX * dstW;
  float destY = (dstH - destH) * 0.5f + xf.panY * dstH;

  int x0 = std::max(0, static_cast<int>(std::floor(destX)));
  int y0 = std::max(0, static_cast<int>(std::floor(destY)));
  int x1 = std::min(dstW, static_cast<int>(std::ceil(destX + destW)));
  int y1 = std::min(dstH, static_cast<int>(std::ceil(destY + destH)));

  for (int y = y0; y < y1; ++y) {
    float v = (y - destY) / std::max(1.0f, destH);
    float srcYNorm = crop.y + v * crop.h;
    int sy = std::clamp(static_cast<int>(srcYNorm * src.height), 0,
                        src.height - 1);

    for (int x = x0; x < x1; ++x) {
      float u = (x - destX) / std::max(1.0f, destW);
      float srcXNorm = crop.x + u * crop.w;
      int sx = std::clamp(static_cast<int>(srcXNorm * src.width), 0,
                          src.width - 1);

      const uint8_t *s =
          &src.rgba[(static_cast<size_t>(sy) * src.width + sx) * 4];
      uint8_t *d = &dst[(static_cast<size_t>(y) * dstW + x) * 4];
      std::memcpy(d, s, 4);
    }
  }
}

// Masks `buf` (dimensions w x h) down to `region` (normalized):
// everything outside the region is replaced with near-black, and the
// kept area is left at its original size and position - cropping
// does not re-scale (zoom into) the kept pixels.
void applyCanvasRegion(std::vector<uint8_t> &buf, int w, int h,
                       const NormRect &region) {
  NormRect r = region;
  if (r.isDegenerate())
    return; // full-frame, nothing to do

  int rx0 = std::clamp(static_cast<int>(r.x * w), 0, w - 1);
  int ry0 = std::clamp(static_cast<int>(r.y * h), 0, h - 1);
  int rw = std::max(1, static_cast<int>(r.w * w));
  int rh = std::max(1, static_cast<int>(r.h * h));
  int rx1 = std::min(w, rx0 + rw);
  int ry1 = std::min(h, ry0 + rh);

  for (int y = 0; y < h; ++y) {
    bool inRowBand = (y >= ry0 && y < ry1);
    for (int x = 0; x < w; ++x) {
      if (inRowBand && x >= rx0 && x < rx1)
        continue;
      uint8_t *d = &buf[(static_cast<size_t>(y) * w + x) * 4];
      d[0] = d[1] = d[2] = BlackSweepEffect::kNearBlack;
      d[3] = 255;
    }
  }
}

} // namespace

DecodedFrame compositeFrame(Project &project,
                            double globalTimelineSec, int outWidth,
                            int outHeight, int maxSourceDecodeWidth) {
  DecodedFrame out;
  out.width = outWidth;
  out.height = outHeight;
  out.rgba.assign(static_cast<size_t>(outWidth) * outHeight * 4, 0);
  for (size_t i = 0; i < out.rgba.size(); i += 4) {
    out.rgba[i + 0] = out.rgba[i + 1] = out.rgba[i + 2] =
        BlackSweepEffect::kNearBlack;
    out.rgba[i + 3] = 255;
  }

  auto cursor = project.timeline().resolve(globalTimelineSec);
  if (cursor) {
    auto source =
        MediaSourceCache::instance().get(cursor->clip->sourcePath());
    DecodedFrame decoded;
    if (source->isOpen() &&
        source->getFrameAtSec(cursor->sourceTimeSec,
                              maxSourceDecodeWidth, decoded)) {
      blitTransformed(decoded, cursor->clip->transform(), out.rgba,
                      outWidth, outHeight);
    }
  }

  applyCanvasRegion(out.rgba, outWidth, outHeight,
                    project.canvas().region);

  if (project.effects().blackSweepEnabled) {
    double total = project.timeline().totalDurationSec();
    auto timing = BlackSweepEffect::timingFor(
        globalTimelineSec, total, project.effects().sweepDurationSec);
    if (timing.phase != BlackSweepEffect::Phase::None) {
      for (int y = 0; y < outHeight; ++y) {
        for (int x = 0; x < outWidth; ++x) {
          float vis = BlackSweepEffect::visibilityAt(
              x, y, outWidth, outHeight, timing.phase,
              timing.progress);
          BlackSweepEffect::applyToPixel(
              &out.rgba[(static_cast<size_t>(y) * outWidth + x) * 4],
              vis);
        }
      }
    }
  }

  return out;
}

} // namespace ve
