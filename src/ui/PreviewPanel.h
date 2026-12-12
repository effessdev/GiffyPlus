#pragma once

namespace ve {
class Application;

// Draws the preview image plus the interactive overlays for spec
// items 5 and 6: dragging a crop-box to set the canvas
// resolution/aspect, and dragging/scrolling to pan & zoom the
// selected clip. Which behaviour is active is controlled by
// UiState::dragMode, toggled by the toolbar's "Crop" button (see
// TimelinePanel) rather than by controls drawn here. Called inline
// into whatever region UIManager has already sized - this does not
// open its own window.
class PreviewPanel {
public:
  static void draw(Application &app);
};

} // namespace ve
