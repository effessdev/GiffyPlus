#pragma once

namespace ve {
class Application;

// Export settings (format/resolution/fps/quality - spec items 8-9) plus
// the 4 save-mode buttons (spec item 10) and a progress bar for the
// background export thread owned by Application.
class ExportDialog {
public:
    static void draw(Application& app);
};

} // namespace ve
