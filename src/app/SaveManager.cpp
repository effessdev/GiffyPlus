#include "app/SaveManager.h"
#include <filesystem>

namespace fs = std::filesystem;

namespace ve {

std::optional<std::string> SaveManager::resolvePath(const Project& project, SaveMode mode,
                                                      const std::optional<std::string>& explicitPath) {
    const char* ext = toExtension(project.exportSettings().format);

    switch (mode) {
        case SaveMode::OverwriteSource: {
            if (!project.sourceFilePath()) return std::nullopt;
            fs::path src(*project.sourceFilePath());
            // Overwrite in place but normalize the extension to match the
            // currently selected export format (we cannot "overwrite" into
            // a different container in a meaningful way otherwise).
            return (src.parent_path() / (src.stem().string() + "." + ext)).string();
        }

        case SaveMode::NumberedCopy: {
            if (!project.sourceFilePath()) return std::nullopt;
            fs::path src(*project.sourceFilePath());
            fs::path dir = src.parent_path();
            std::string stem = src.stem().string();
            for (int n = 1; n < 100000; ++n) {
                fs::path candidate = dir / (stem + "_" + std::to_string(n) + "." + ext);
                if (!fs::exists(candidate)) return candidate.string();
            }
            return std::nullopt; // astronomically unlikely
        }

        case SaveMode::SaveAs:
            return explicitPath; // caller got this from a save-file dialog

        case SaveMode::OverwriteLastSave:
            return project.lastSavePath();
    }
    return std::nullopt;
}

} // namespace ve
