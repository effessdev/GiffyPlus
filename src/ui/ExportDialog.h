#pragma once

namespace ve {
class Application;

// The right-hand Export sidebar: format/framerate/resolution/quality
// controls (spec items 8-9), the save-mode buttons (spec item 10), plus
// "Open Video Source Folder" and "Discard and Start Over" utility
// actions. Drawn inline into whatever fixed-width region UIManager has
// already sized - this does not open its own window.
class ExportDialog {
public:
    static void draw(Application& app);
};

} // namespace ve
