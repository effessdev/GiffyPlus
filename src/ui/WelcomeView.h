#pragma once

namespace ve {
class Application;

// Shown in the center area instead of the preview when the timeline has
// no clips yet: "Open file" / "Record screen" entry points plus the
// capture-cursor toggle, matching the reference empty state.
class WelcomeView {
public:
    static void draw(Application& app);
};

} // namespace ve
