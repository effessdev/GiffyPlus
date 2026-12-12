#pragma once

namespace ve {
class Application;

// Draws the clip sequence: proportionally-sized blocks the user can
// select, drag-reorder, trim from either edge, and set the speed of; plus
// a scrub bar/playhead and a Split button that cuts the clip under the
// playhead (spec item 3).
class TimelinePanel {
public:
    static void draw(Application& app);
};

} // namespace ve
