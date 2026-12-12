#pragma once
#include "project/Project.h"
#include <string>
#include <optional>

namespace ve {

// Implements the 4 save modes from the spec. Each mode only has to figure
// out *where* to write; the actual rendering is always Exporter::run()
// using project.exportSettings(). Call canOverwriteLastSave() to decide
// whether to grey out that option in the UI (disabled until a first save
// has happened).
class SaveManager {
public:
    // Resolves the output path for a given mode. Returns std::nullopt if
    // the mode cannot be resolved right now (e.g. OverwriteLastSave before
    // any save has happened, or OverwriteSource/NumberedCopy with no
    // source file open) - the caller should prompt instead, or for SaveAs,
    // the caller supplies `explicitPath` itself (from the save-file
    // dialog) and this just validates/normalizes it.
    static std::optional<std::string> resolvePath(const Project& project, SaveMode mode,
                                                    const std::optional<std::string>& explicitPath = std::nullopt);

    static bool canOverwriteLastSave(const Project& project) {
        return project.lastSavePath().has_value();
    }
    static bool canOverwriteSourceOrNumberedCopy(const Project& project) {
        return project.sourceFilePath().has_value();
    }
};

} // namespace ve
