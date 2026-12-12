#pragma once

namespace ve {
class Application;

// Draws the preview image plus the interactive overlays for spec items 5
// and 6: dragging a crop-box to set the canvas resolution/aspect, and
// dragging/scrolling to pan & zoom the selected clip. Which behaviour is
// active is controlled by UiState::dragMode (a small toggle drawn above
// the image).
class PreviewPanel {
public:
    static void draw(Application& app);
};

} // namespace ve
