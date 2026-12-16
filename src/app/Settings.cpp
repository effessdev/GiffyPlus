#include "app/Settings.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

namespace ve {

Settings &Settings::instance() {
  static Settings s;
  return s;
}

std::string Settings::configFilePath() {
#if defined(_WIN32)
  const char *appData = std::getenv("APPDATA");
  fs::path base = appData ? fs::path(appData) : fs::path(".");
#elif defined(__APPLE__)
  const char *home = std::getenv("HOME");
  fs::path base = home
                      ? fs::path(home) / "Library/Application Support"
                      : fs::path(".");
#else
  const char *xdg = std::getenv("XDG_CONFIG_HOME");
  const char *home = std::getenv("HOME");
  fs::path base =
      xdg ? fs::path(xdg)
          : (home ? fs::path(home) / ".config" : fs::path("."));
#endif
  fs::path dir = base / "VideoEditor";
  std::error_code ec;
  fs::create_directories(dir, ec);
  return (dir / "settings.json").string();
}

void Settings::load() {
  std::ifstream in(configFilePath());
  if (!in.good())
    return;
  try {
    nlohmann::json j;
    in >> j;
    if (j.contains("recordingFolder") &&
        j["recordingFolder"].is_string()) {
      recordingFolder_ = j["recordingFolder"].get<std::string>();
    }
    if (j.contains("blackSweepEnabled") &&
        j["blackSweepEnabled"].is_boolean()) {
      blackSweepEnabled_ = j["blackSweepEnabled"].get<bool>();
    }
    if (j.contains("sweepDurationSec") &&
        j["sweepDurationSec"].is_number()) {
      sweepDurationSec_ = j["sweepDurationSec"].get<double>();
    }
    if (j.contains("exportFormat") &&
        j["exportFormat"].is_number_integer()) {
      int raw = j["exportFormat"].get<int>();
      if (raw >= static_cast<int>(ExportFormat::WebP) &&
          raw <= static_cast<int>(ExportFormat::WebM)) {
        exportFormat_ = static_cast<ExportFormat>(raw);
      }
    }
    if (j.contains("exportFps") && j["exportFps"].is_number()) {
      exportFps_ = j["exportFps"].get<double>();
    }
    if (j.contains("exportWidth") &&
        j["exportWidth"].is_number_integer()) {
      exportWidth_ = j["exportWidth"].get<int>();
    }
    if (j.contains("exportHeight") &&
        j["exportHeight"].is_number_integer()) {
      exportHeight_ = j["exportHeight"].get<int>();
    }
    if (j.contains("exportQuality") &&
        j["exportQuality"].is_number_integer()) {
      exportQuality_ = j["exportQuality"].get<int>();
    }
  } catch (...) {
    // Corrupt/missing settings file: fall back to defaults silently.
  }
}

void Settings::save() const {
  nlohmann::json j;
  if (recordingFolder_)
    j["recordingFolder"] = *recordingFolder_;
  j["blackSweepEnabled"] = blackSweepEnabled_;
  j["sweepDurationSec"] = sweepDurationSec_;
  j["exportFormat"] = static_cast<int>(exportFormat_);
  j["exportFps"] = exportFps_;
  j["exportWidth"] = exportWidth_;
  j["exportHeight"] = exportHeight_;
  j["exportQuality"] = exportQuality_;
  std::ofstream out(configFilePath());
  if (out.good())
    out << j.dump(2);
}

void Settings::setRecordingFolder(std::string path) {
  recordingFolder_ = std::move(path);
  save();
}

void Settings::setBlackSweepEnabled(bool v) {
  blackSweepEnabled_ = v;
  save();
}

void Settings::setSweepDurationSec(double v) {
  sweepDurationSec_ = v;
  save();
}

void Settings::setExportFormat(ExportFormat f) {
  exportFormat_ = f;
  save();
}

void Settings::setExportFps(double fps) {
  exportFps_ = fps;
  save();
}

void Settings::setExportResolution(int w, int h) {
  exportWidth_ = w;
  exportHeight_ = h;
  save();
}

void Settings::setExportQuality(int q) {
  exportQuality_ = q;
  save();
}

} // namespace ve
