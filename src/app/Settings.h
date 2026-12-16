#pragma once
#include "project/Project.h"
#include <optional>
#include <string>

namespace ve {

// Persistent, app-wide settings (as opposed to Project, which is
// per-edit). Stored as JSON in the platform user-config directory.
class Settings {
public:
  static Settings &instance();

  // Folder screen recordings are written into. Empty until the user
  // has picked one (first-run prompt); can be changed later from the
  // Settings dialog.
  const std::optional<std::string> &recordingFolder() const {
    return recordingFolder_;
  }
  void setRecordingFolder(std::string path);

  bool hasRecordingFolder() const {
    return recordingFolder_.has_value();
  }

  // Remembered editing/export preferences, applied to each new or
  // reset Project (see Application::applyPersistedSettings). Defaults
  // here mirror EffectSettings/ExportSettings' own compile-time
  // defaults, used only until the user changes something and it gets
  // saved for the first time.
  bool blackSweepEnabled() const { return blackSweepEnabled_; }
  double sweepDurationSec() const { return sweepDurationSec_; }
  ExportFormat exportFormat() const { return exportFormat_; }
  double exportFps() const { return exportFps_; }
  int exportWidth() const { return exportWidth_; }
  int exportHeight() const { return exportHeight_; }
  int exportQuality() const { return exportQuality_; }

  void setBlackSweepEnabled(bool v);
  void setSweepDurationSec(double v);
  void setExportFormat(ExportFormat f);
  void setExportFps(double fps);
  void setExportResolution(int w, int h);
  void setExportQuality(int q);

  void load();
  void save() const;

  static std::string configFilePath();

private:
  Settings() = default;
  std::optional<std::string> recordingFolder_;

  bool blackSweepEnabled_ = true;
  double sweepDurationSec_ = 0.6;
  ExportFormat exportFormat_ = ExportFormat::WebP;
  double exportFps_ = 30.0;
  int exportWidth_ = 1920;
  int exportHeight_ = 1080;
  int exportQuality_ = 80;
};

} // namespace ve
