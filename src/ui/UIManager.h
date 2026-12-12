#pragma once

namespace ve {
class Application;

// Top-level per-frame draw: docking space, menu bar, the record banner,
// keep/discard-recording and first-run modals, and dispatch to
// PreviewPanel / TimelinePanel / ExportDialog.
class UIManager {
public:
    static void draw(Application& app);
};

} // namespace ve
