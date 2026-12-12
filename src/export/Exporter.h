#pragma once
#include "project/Project.h"
#include <string>
#include <functional>
#include <atomic>

namespace ve {

struct ExportResult {
    bool success = false;
    std::string errorMessage;
};

// Renders the Project to `outputPath` using project.exportSettings() for
// resolution/fps/quality and project.exportSettings().format to pick the
// muxer/codec. Runs synchronously on whichever thread calls it - callers
// (UI) are expected to run this on a background thread and poll
// `progress01` / `cancelRequested` from the UI thread.
class Exporter {
public:
    static ExportResult run(Project& project, const std::string& outputPath,
                             std::function<void(float progress01)> onProgress,
                             std::atomic<bool>* cancelRequested);
};

} // namespace ve
