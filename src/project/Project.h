#pragma once
#include "timeline/Clip.h"
#include "timeline/Timeline.h"
#include <optional>
#include <string>

namespace ve {

// The canvas is the output frame. Its aspect/resolution is set by
// dragging a crop box over the preview (see PreviewPanel) rather than
// typing numbers; `region` is that crop box in normalized coordinates
// of the *first visible frame*, and width/height is the resulting
// pixel resolution (editable only from the export dialog, independent
// of the crop box's own aspect so the user can still pick an exact
// pixel size at export time).
struct CanvasSettings {
  NormRect region{0.f, 0.f, 1.f, 1.f};
  int width = 1920;
  int height = 1080;
};

enum class ExportFormat { WebP, Gif, Mp4, Mov, Mkv, WebM };

struct EffectSettings {
  bool blackSweepEnabled = true;
  // Fraction of the whole video's duration spent on the intro reveal
  // / outro hide sweep. Kept small and fixed for now; exposed as a
  // single checkbox per the spec, not a tunable - future work can
  // expose this.
  double sweepDurationSec =
      0.1; // minimum allowed by the slider /
           // BlackSweepEffect::timingFor's clamp
};

struct ExportSettings {
  ExportFormat format = ExportFormat::WebP;
  int width = 1920;
  int height = 1080;
  double fps = 30.0;
  // 0..100, meaning is format-dependent (CRF-derived for
  // mp4/mkv/webm/mov, quality/compression level for webp, color count
  // / dithering for gif).
  int quality = 80;
};

enum class SaveMode {
  OverwriteSource,
  NumberedCopy,
  SaveAs,
  OverwriteLastSave
};

// A Project is everything that goes into the .vep project file: the
// edit sequence, canvas, effect toggle and the last-used export
// settings/path (needed for the "overwrite last save" save mode).
class Project {
public:
  Timeline &timeline() { return timeline_; }
  const Timeline &timeline() const { return timeline_; }

  CanvasSettings &canvas() { return canvas_; }
  const CanvasSettings &canvas() const { return canvas_; }

  EffectSettings &effects() { return effects_; }
  const EffectSettings &effects() const { return effects_; }

  ExportSettings &exportSettings() { return exportSettings_; }
  const ExportSettings &exportSettings() const {
    return exportSettings_;
  }

  const std::optional<std::string> &sourceFilePath() const {
    return sourceFilePath_;
  }
  void setSourceFilePath(std::string p) {
    sourceFilePath_ = std::move(p);
  }

  const std::optional<std::string> &lastSavePath() const {
    return lastSavePath_;
  }
  void setLastSavePath(std::string p) {
    lastSavePath_ = std::move(p);
  }

  bool dirty = false;

private:
  Timeline timeline_;
  CanvasSettings canvas_;
  EffectSettings effects_;
  ExportSettings exportSettings_;
  std::optional<std::string>
      sourceFilePath_; // first file opened / recorded into this
                       // project
  std::optional<std::string>
      lastSavePath_; // for SaveMode::OverwriteLastSave
};

const char *toExtension(ExportFormat f);
const char *toDisplayName(ExportFormat f);

} // namespace ve
