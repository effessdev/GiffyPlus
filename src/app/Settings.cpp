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
  } catch (...) {
    // Corrupt/missing settings file: fall back to defaults silently.
  }
}

void Settings::save() const {
  nlohmann::json j;
  if (recordingFolder_)
    j["recordingFolder"] = *recordingFolder_;
  std::ofstream out(configFilePath());
  if (out.good())
    out << j.dump(2);
}

void Settings::setRecordingFolder(std::string path) {
  recordingFolder_ = std::move(path);
  save();
}

} // namespace ve
