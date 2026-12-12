#pragma once
#include <cstdint>
#include <string>

namespace ve {

// The "black sweep" effect from the spec: a diagonal line of slope 2
// sweeps left-to-right. At the very start of the whole exported
// video, the frame begins fully hidden (near-black/grey) and the
// sweep reveals it left-to-right. At the very end, the sweep hides it
// again, left-to-right, ending on near-black. Everything in between
// plays normally.
//
// The same math (maskAt) drives both:
//   - the CPU preview overlay (PreviewPlayer blends it into the RGBA
//   frame)
//   - the parameters handed to the export filter-graph builder
//   (Exporter)
// so the preview and the export agree on timing even though the
// preview renders at a lower resolution.
class BlackSweepEffect {
public:
  static constexpr float kSlope =
      2.0f; // dy/dx of the sweep line, in pixel space
  static constexpr float kEdgeSoftnessPx =
      2.0f; // antialiasing band width
  static constexpr uint8_t kNearBlack =
      10; // "not truly black, but near black" grey level

  enum class Phase { None, Intro, Outro };

  // Given the clip's position in the *exported* video, returns which
  // phase applies and, if any, the 0..1 progress through that phase.
  // introOutroDurationSec is EffectSettings::sweepDurationSec.
  struct Timing {
    Phase phase = Phase::None;
    float progress = 0.f; // 0..1
  };
  static Timing timingFor(double timeSec, double totalDurationSec,
                          double introOutroDurationSec);

  // Returns how "visible" pixel (px,py) is - in [0,1], 1 = fully the
  // original pixel, 0 = fully replaced with kNearBlack - for a canvas
  // of size (widthPx, heightPx) at the given phase/progress.
  static float visibilityAt(int px, int py, int widthPx, int heightPx,
                            Phase phase, float progress);

  // Blends a single RGBA pixel in-place according to visibilityAt().
  static void applyToPixel(uint8_t *rgba, float visibility);

  // Builds an ffmpeg `geq`-based filter string fragment that
  // approximates the same sweep for the export filter-graph,
  // parameterized by the frame rate (geq has no direct time input, so
  // we drive it off frame number N and the known fps) and the clip's
  // position within the overall exported timeline. This is the piece
  // most worth revisiting once there is a real ffmpeg environment to
  // iterate the expression in; see README "Known rough edges".
  static std::string buildGeqExpr(double fps, double clipStartSec,
                                  double clipDurationSec,
                                  double totalDurationSec,
                                  double introOutroDurationSec,
                                  int width, int height);
};

} // namespace ve
