#include "ui/PreviewPanel.h"
#include "app/Application.h"
#include <imgui.h>
#include <algorithm>

namespace ve {

namespace {

// Draws a draggable rectangle (in normalized 0..1 coordinates of the
// image) over the image's on-screen bounds. Returns true and writes the
// updated rect if the user moved or resized it this frame.
bool dragRectOverlay(const char* idPrefix, ImVec2 imageMin, ImVec2 imageMax, NormRect& rect) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 size = { imageMax.x - imageMin.x, imageMax.y - imageMin.y };

    ImVec2 rMin = { imageMin.x + rect.x * size.x, imageMin.y + rect.y * size.y };
    ImVec2 rMax = { rMin.x + rect.w * size.x, rMin.y + rect.h * size.y };

    dl->AddRect(rMin, rMax, IM_COL32(255, 210, 0, 255), 0.f, 0, 2.0f);

    bool changed = false;
    constexpr float kHandle = 10.f;

    // Whole-rect move: an invisible button over the interior (inset so it
    // doesn't fight with the corner handles below).
    ImGui::SetCursorScreenPos({ rMin.x + kHandle, rMin.y + kHandle });
    ImGui::PushID(idPrefix);
    ImGui::InvisibleButton("move", { std::max(1.f, rMax.x - rMin.x - 2 * kHandle),
                                      std::max(1.f, rMax.y - rMin.y - 2 * kHandle) });
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        ImVec2 d = ImGui::GetIO().MouseDelta;
        rect.x = std::clamp(rect.x + d.x / size.x, 0.f, 1.f - rect.w);
        rect.y = std::clamp(rect.y + d.y / size.y, 0.f, 1.f - rect.h);
        changed = true;
    }

    // Four corner handles; dragging one resizes, keeping the opposite
    // corner fixed.
    struct Corner { const char* id; ImVec2 pos; bool fixX, fixY; };
    Corner corners[4] = {
        { "tl", rMin, false, false },
        { "tr", { rMax.x, rMin.y }, true, false },
        { "bl", { rMin.x, rMax.y }, false, true },
        { "br", rMax, true, true },
    };
    for (auto& c : corners) {
        ImGui::SetCursorScreenPos({ c.pos.x - kHandle * 0.5f, c.pos.y - kHandle * 0.5f });
        ImGui::InvisibleButton(c.id, { kHandle, kHandle });
        dl->AddRectFilled({ c.pos.x - kHandle * 0.5f, c.pos.y - kHandle * 0.5f },
                           { c.pos.x + kHandle * 0.5f, c.pos.y + kHandle * 0.5f },
                           IM_COL32(255, 210, 0, 255));
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            ImVec2 d = ImGui::GetIO().MouseDelta;
            float dxN = d.x / size.x, dyN = d.y / size.y;
            float left = rect.x, top = rect.y, right = rect.x + rect.w, bottom = rect.y + rect.h;
            if (c.fixX) right = std::clamp(right + dxN, left + 0.05f, 1.f);
            else left = std::clamp(left + dxN, 0.f, right - 0.05f);
            if (c.fixY) bottom = std::clamp(bottom + dyN, top + 0.05f, 1.f);
            else top = std::clamp(top + dyN, 0.f, bottom - 0.05f);
            rect.x = left; rect.y = top; rect.w = right - left; rect.h = bottom - top;
            changed = true;
        }
    }
    ImGui::PopID();
    return changed;
}

} // namespace

void PreviewPanel::draw(Application& app) {
    ImGui::Begin("Preview");

    UiState& ui = app.ui();
    if (ImGui::RadioButton("Canvas crop", ui.dragMode == PreviewDragMode::CanvasCrop)) {
        ui.dragMode = PreviewDragMode::CanvasCrop;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Move/zoom clip", ui.dragMode == PreviewDragMode::ClipTransform)) {
        ui.dragMode = PreviewDragMode::ClipTransform;
    }
    ImGui::TextDisabled(ui.dragMode == PreviewDragMode::CanvasCrop
        ? "Drag the box to set the canvas crop/aspect."
        : "Drag inside the image to pan the selected clip; scroll to zoom.");

    ImVec2 avail = ImGui::GetContentRegionAvail();
    float aspect = 16.f / 9.f;
    ImVec2 imgSize = avail.x / aspect <= avail.y ? ImVec2{ avail.x, avail.x / aspect }
                                                  : ImVec2{ avail.y * aspect, avail.y };

    ImVec2 cursor = ImGui::GetCursorScreenPos();
    ImVec2 imgMin = cursor;
    ImVec2 imgMax = { cursor.x + imgSize.x, cursor.y + imgSize.y };

    if (app.previewTexture()) {
        ImGui::Image(reinterpret_cast<ImTextureID>(app.previewTexture()), imgSize);
    } else {
        ImGui::Dummy(imgSize);
    }

    if (ui.dragMode == PreviewDragMode::CanvasCrop) {
        dragRectOverlay("canvas_crop", imgMin, imgMax, app.project().canvas().region);
    } else if (ui.selectedClipIndex >= 0 &&
               ui.selectedClipIndex < static_cast<int>(app.project().timeline().clips().size())) {
        Clip& clip = app.project().timeline().clips()[ui.selectedClipIndex];
        Transform& xf = clip.transform();

        ImGui::SetCursorScreenPos(imgMin);
        ImGui::InvisibleButton("clip_pan_zoom", imgSize);
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            ImVec2 d = ImGui::GetIO().MouseDelta;
            xf.panX = std::clamp(xf.panX + d.x / imgSize.x, -1.f, 1.f);
            xf.panY = std::clamp(xf.panY + d.y / imgSize.y, -1.f, 1.f);
        }
        if (ImGui::IsItemHovered()) {
            float wheel = ImGui::GetIO().MouseWheel;
            if (wheel != 0.f) xf.zoom = std::clamp(xf.zoom * (1.f + wheel * 0.1f), 0.2f, 5.f);
        }
    } else {
        ImGui::SetCursorScreenPos(imgMin);
        ImGui::Dummy(imgSize);
        ImGui::TextDisabled("Select a clip in the timeline to move/zoom it.");
    }

    ImGui::End();
}

} // namespace ve
