#pragma once

namespace ve {

// A flatter, darker ImGui color/spacing scheme (near-black panels, a
// blue accent) closer to the reference look the UI was redesigned to
// match. Call once, after ImGui::StyleColorsDark(), before the first
// frame.
void applyTheme();

} // namespace ve
