#pragma once

namespace ve {
class Application;

// Top-level per-frame draw: a single fixed-layout root window (menu
// bar + a center pane that's either the Preview or the Welcome empty
// state, a collapsible Export sidebar, and a bottom Timeline strip),
// plus the record banner and the keep/discard-recording and first-run
// modals.
class UIManager {
public:
  static void draw(Application &app);
};

} // namespace ve
