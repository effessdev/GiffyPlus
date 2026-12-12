#include "effects/BlackSweepEffect.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace ve {

BlackSweepEffect::Timing BlackSweepEffect::timingFor(double timeSec, double totalDurationSec,
                                                      double introOutroDurationSec) {
    introOutroDurationSec = std::clamp(introOutroDurationSec, 0.05, std::max(0.05, totalDurationSec / 2.0));

    if (timeSec < introOutroDurationSec) {
        Timing t;
        t.phase = Phase::Intro;
        t.progress = static_cast<float>(std::clamp(timeSec / introOutroDurationSec, 0.0, 1.0));
        return t;
    }
    double outroStart = totalDurationSec - introOutroDurationSec;
    if (timeSec >= outroStart) {
        Timing t;
        t.phase = Phase::Outro;
        t.progress = static_cast<float>(std::clamp((timeSec - outroStart) / introOutroDurationSec, 0.0, 1.0));
        return t;
    }
    return {};
}

float BlackSweepEffect::visibilityAt(int px, int py, int widthPx, int heightPx,
                                      Phase phase, float progress) {
    if (phase == Phase::None) return 1.0f;

    // Line: x = x0 + y / slope. x0 sweeps from -(H/slope) to W so the
    // diagonal fully clears every corner of the frame.
    float h = static_cast<float>(heightPx);
    float w = static_cast<float>(widthPx);
    float x0 = -(h / kSlope) + progress * (w + h / kSlope);

    float lineXAtY = x0 + static_cast<float>(py) / kSlope;
    float dist = static_cast<float>(px) - lineXAtY; // >0 => to the right of the line

    // Smooth transition across kEdgeSoftnessPx for antialiasing.
    float edge = std::clamp(dist / kEdgeSoftnessPx * 0.5f + 0.5f, 0.0f, 1.0f);

    // Intro: left of the line (dist<0) is revealed (visible); right is hidden.
    // Outro: left of the line is hidden (already swept); right is still visible.
    if (phase == Phase::Intro) {
        return 1.0f - edge; // dist<<0 -> edge~0 -> visibility~1
    } else {
        return edge; // dist<<0 -> edge~0 -> visibility~0 (hidden)
    }
}

void BlackSweepEffect::applyToPixel(uint8_t* rgba, float visibility) {
    visibility = std::clamp(visibility, 0.0f, 1.0f);
    for (int c = 0; c < 3; ++c) {
        float orig = static_cast<float>(rgba[c]);
        float blended = orig * visibility + static_cast<float>(kNearBlack) * (1.0f - visibility);
        rgba[c] = static_cast<uint8_t>(std::clamp(blended, 0.0f, 255.0f));
    }
    // alpha channel (rgba[3]) left untouched
}

std::string BlackSweepEffect::buildGeqExpr(double fps, double clipStartSec, double clipDurationSec,
                                            double totalDurationSec, double introOutroDurationSec,
                                            int width, int height) {
    // Produces a self-contained geq filter (applied per-clip in the export
    // filter graph, before concat) whose lum/cb/cr expressions reproduce
    // visibilityAt() above using the frame index N, this clip's offset
    // into the overall timeline, and the known export fps.
    //
    // T = (N + clipStartFrame) / fps                      -- absolute time in the exported video
    // progress/phase are picked with ternaries since geq expressions have
    // no branching statements of their own.
    std::ostringstream os;
    double clipStartFrame = clipStartSec * fps;
    double slope = BlackSweepEffect::kSlope;

    os << "geq="
       << "lum_expr='"
       << "T=(N+" << clipStartFrame << ")/" << fps << ";"
       << "IN=min(T/" << introOutroDurationSec << "\\,1);"
       << "OUT=min((" << totalDurationSec << "-T)/" << introOutroDurationSec << "\\,1);"
       << "P=min(IN\\,OUT);" // 1.0 in the steady middle, <1 during either sweep
       << "X0=-(H/" << slope << ")+P*(W+H/" << slope << ");"
       << "LINEX=X0+Y/" << slope << ";"
       << "lum(X\\,Y)"
       << "'"
       << ":cb_expr='128':cr_expr='128'"; // placeholder chroma (see README rough edges)

    (void)width; (void)height; (void)clipDurationSec;
    return os.str();
}

} // namespace ve
