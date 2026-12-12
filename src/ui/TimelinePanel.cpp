#include "ui/TimelinePanel.h"
#include "app/Application.h"
#include <imgui.h>
#include <algorithm>
#include <cstdio>

namespace ve {

namespace {
constexpr float kPixelsPerSecondDefault = 80.f;
constexpr float kTrackHeight = 64.f;
constexpr float kTrimHandleWidth = 8.f;

std::string formatTime(double sec) {
    int m = static_cast<int>(sec) / 60;
    double s = sec - m * 60;
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d:%05.2f", m, s);
    return buf;
}
}

void TimelinePanel::draw(Application& app) {
    ImGui::Begin("Timeline");

    Timeline& timeline = app.project().timeline();
    UiState& ui = app.ui();

    double total = timeline.totalDurationSec();
    ImGui::Text("Total: %s", formatTime(total).c_str());
    ImGui::SameLine();
    if (ImGui::Button("Split at playhead")) {
        timeline.splitAt(ui.playheadSec);
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120);
    float playheadF = static_cast<float>(ui.playheadSec);
    if (ImGui::SliderFloat("Playhead", &playheadF, 0.f, static_cast<float>(std::max(0.01, total)))) {
        ui.playheadSec = playheadF;
    }

    ImGui::Separator();

    float pxPerSec = kPixelsPerSecondDefault;
    ImGui::BeginChild("clips_scroll", ImVec2(0, kTrackHeight + 24), false, ImGuiWindowFlags_HorizontalScrollbar);

    ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    float x = origin.x;
    auto& clips = timeline.clips();
    for (int i = 0; i < static_cast<int>(clips.size()); ++i) {
        Clip& clip = clips[i];
        float w = std::max(24.0, clip.timelineDurationSec() * pxPerSec);

        ImGui::PushID(i);
        ImGui::SetCursorScreenPos({ x, origin.y });

        bool selected = (ui.selectedClipIndex == i);
        ImVec4 col = selected ? ImVec4(0.30f, 0.45f, 0.75f, 1.0f) : ImVec4(0.25f, 0.25f, 0.28f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Button, col);
        ImGui::Button(clip.displayName().c_str(), { w, kTrackHeight });
        ImGui::PopStyleColor();

        if (ImGui::IsItemClicked()) ui.selectedClipIndex = i;

        // Drag-and-drop reorder: each clip block is both a drag source and
        // a drop target keyed by its current index.
        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
            ImGui::SetDragDropPayload("VE_CLIP_INDEX", &i, sizeof(int));
            ImGui::Text("Move %s", clip.displayName().c_str());
            ImGui::EndDragDropSource();
        }
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("VE_CLIP_INDEX")) {
                int fromIndex = *static_cast<const int*>(payload->Data);
                timeline.reorder(fromIndex, i);
                ui.selectedClipIndex = i;
            }
            ImGui::EndDragDropTarget();
        }

        // Trim handles on the left/right edges.
        ImGui::SetCursorScreenPos({ x, origin.y });
        ImGui::InvisibleButton("trimL", { kTrimHandleWidth, kTrackHeight });
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            double deltaSec = ImGui::GetIO().MouseDelta.x / pxPerSec * clip.speed();
            clip.moveStart(deltaSec);
        }
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

        ImGui::SetCursorScreenPos({ x + w - kTrimHandleWidth, origin.y });
        ImGui::InvisibleButton("trimR", { kTrimHandleWidth, kTrackHeight });
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            double deltaSec = ImGui::GetIO().MouseDelta.x / pxPerSec * clip.speed();
            clip.moveEnd(deltaSec);
        }
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

        dl->AddRectFilled({ x, origin.y }, { x + kTrimHandleWidth, origin.y + kTrackHeight }, IM_COL32(255,255,255,60));
        dl->AddRectFilled({ x + w - kTrimHandleWidth, origin.y }, { x + w, origin.y + kTrackHeight }, IM_COL32(255,255,255,60));

        ImGui::PopID();
        x += w + 4.f;
    }

    // Playhead line.
    float playheadX = origin.x + static_cast<float>(ui.playheadSec) * pxPerSec;
    dl->AddLine({ playheadX, origin.y }, { playheadX, origin.y + kTrackHeight }, IM_COL32(255, 60, 60, 255), 2.0f);

    ImGui::EndChild();

    ImGui::Separator();
    if (ui.selectedClipIndex >= 0 && ui.selectedClipIndex < static_cast<int>(clips.size())) {
        Clip& clip = clips[ui.selectedClipIndex];
        ImGui::Text("Selected: %s", clip.displayName().c_str());

        float speed = static_cast<float>(clip.speed());
        ImGui::SetNextItemWidth(160);
        if (ImGui::SliderFloat("Speed", &speed, 0.1f, 8.0f, "%.2fx")) {
            clip.setSpeed(speed);
        }
        ImGui::SameLine();
        if (ImGui::Button("Remove clip")) {
            timeline.removeClip(ui.selectedClipIndex);
            ui.selectedClipIndex = -1;
        }
    } else {
        ImGui::TextDisabled("No clip selected.");
    }

    ImGui::End();
}

} // namespace ve
