#pragma once
#include <string>
#include <optional>

namespace ve {

// Persistent, app-wide settings (as opposed to Project, which is per-edit).
// Stored as JSON in the platform user-config directory.
class Settings {
public:
    static Settings& instance();

    // Folder screen recordings are written into. Empty until the user has
    // picked one (first-run prompt); can be changed later from the
    // Settings dialog.
    const std::optional<std::string>& recordingFolder() const { return recordingFolder_; }
    void setRecordingFolder(std::string path);

    bool hasRecordingFolder() const { return recordingFolder_.has_value(); }

    void load();
    void save() const;

    static std::string configFilePath();

private:
    Settings() = default;
    std::optional<std::string> recordingFolder_;
};

} // namespace ve
