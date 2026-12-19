#include "ui/TimelinePanel.h"
#include "app/Application.h"
#include <algorithm>
#include <cstdio>
#include <imgui.h>

namespace ve {

namespace {

constexpr float kRulerHeight = 20.f;
constexpr float kTrackHeight = 56.f;
constexpr float kTrimHandleWidth = 8.f;

std::string formatTime(double sec) {
  int m = static_cast<int>(sec) / 60;
  double s = sec - m * 60;
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%d:%05.2f", m, s);
  return buf;
}

void drawToolbar(Application &app) {
  Timeline &timeline = app.project().timeline();
  UiState &ui = app.ui();
  auto &clips = timeline.clips();
  bool hasSel = ui.selectedClipIndex >= 0 &&
                ui.selectedClipIndex < static_cast<int>(clips.size());

  if (ImGui::Button(ui.isPlaying ? "Pause" : "Play"))
    ui.isPlaying = !ui.isPlaying;
  ImGui::SameLine();

  if (ImGui::Button("Split")) {
    app.pushUndoSnapshot();
    timeline.splitAt(ui.playheadSec);
  }
  ImGui::SameLine();

  if (!hasSel)
    ImGui::BeginDisabled();
  if (ImGui::Button("Delete clip")) {
    app.pushUndoSnapshot();
    timeline.removeClip(ui.selectedClipIndex);
    ui.selectedClipIndex = -1;
  }
  if (!hasSel)
    ImGui::EndDisabled();
  ImGui::SameLine();

  if (!app.canUndo())
    ImGui::BeginDisabled();
  if (ImGui::Button("Undo"))
    app.undo();
  if (!app.canUndo())
    ImGui::EndDisabled();
  ImGui::SameLine();

  bool cropMode = ui.dragMode == PreviewDragMode::CanvasCrop;
  if (cropMode)
    ImGui::PushStyleColor(
        ImGuiCol_Button,
        ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
  if (ImGui::Button("Crop"))
    ui.dragMode = cropMode ? PreviewDragMode::ClipTransform
                           : PreviewDragMode::CanvasCrop;
  if (cropMode)
    ImGui::PopStyleColor();
  ImGui::SameLine();

  if (ImGui::Button("Reset crop")) {
    app.pushUndoSnapshot();
    app.project().canvas().region = NormRect{0.f, 0.f, 1.f, 1.f};
  }
  ImGui::SameLine();

  if (ImGui::Button("Zoom -"))
    ui.timelinePxPerSecond =
        std::max(10.f, ui.timelinePxPerSecond / 1.25f);
  ImGui::SameLine();
  if (ImGui::Button("Zoom +"))
    ui.timelinePxPerSecond =
        std::min(2000.f, ui.timelinePxPerSecond * 1.25f);
  ImGui::SameLine();
  if (ImGui::Button("Fit")) {
    double total = timeline.totalDurationSec();
    float availW = ImGui::GetContentRegionAvail().x +
                   400.f; // rough estimate, good enough to "fit"
    if (total > 0.01)
      ui.timelinePxPerSecond = std::clamp(
          static_cast<float>(availW / total), 10.f, 2000.f);
  }
  ImGui::SameLine();

  ImGui::TextUnformatted("Speed:");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(140);
  float speed =
      hasSel ? static_cast<float>(clips[ui.selectedClipIndex].speed())
             : 1.0f;
  if (!hasSel)
    ImGui::BeginDisabled();
  bool changed =
      ImGui::SliderFloat("##speed", &speed, 0.1f, 8.0f, "%.2fx");
  if (ImGui::IsItemActivated() && hasSel)
    app.pushUndoSnapshot();
  if (changed && hasSel)
    clips[ui.selectedClipIndex].setSpeed(speed);
  if (!hasSel)
    ImGui::EndDisabled();
}

void drawRulerAndStrip(Application &app) {
  Timeline &timeline = app.project().timeline();
  UiState &ui = app.ui();
  auto &clips = timeline.clips();
  double total = timeline.totalDurationSec();
  float pxPerSec = ui.timelinePxPerSecond;

  // Reserve extra height for the horizontal scrollbar itself -
  // otherwise, once zoomed-in content overflows horizontally, the
  // scrollbar eats into the child's own height and triggers an
  // unwanted vertical scrollbar too.
  float reservedHeight =
      kRulerHeight + kTrackHeight + ImGui::GetStyle().ScrollbarSize;
  ImGui::BeginChild("##timeline_scroll", ImVec2(0, reservedHeight),
                    false, ImGuiWindowFlags_HorizontalScrollbar);

  ImVec2 origin = ImGui::GetCursorScreenPos();
  ImDrawList *dl = ImGui::GetWindowDrawList();

  // Adaptive label spacing so labels don't crowd together when zoomed
  // out.
  double secondsPerLabel = 1.0;
  while (secondsPerLabel * pxPerSec < 60.0)
    secondsPerLabel *= 2.0;
  for (double t = 0; t <= total + 0.001; t += secondsPerLabel) {
    float x = origin.x + static_cast<float>(t) * pxPerSec;
    dl->AddLine({x, origin.y + kRulerHeight - 6},
                {x, origin.y + kRulerHeight},
                IM_COL32(255, 255, 255, 90));
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%gs", t);
    dl->AddText({x + 3, origin.y}, IM_COL32(255, 255, 255, 150), buf);
  }

  float trackY = origin.y + kRulerHeight;
  float x = origin.x;
  for (int i = 0; i < static_cast<int>(clips.size()); ++i) {
    Clip &clip = clips[i];
    float w = std::max(24.0, clip.timelineDurationSec() * pxPerSec);

    ImGui::PushID(i);

    // Trim handles are hit-tested first so they can claim mouse-down
    // on the clip's edges before the full-width clip button below
    // gets a chance to treat the press as a reorder drag.
    ImGui::SetCursorScreenPos({x, trackY});
    ImGui::InvisibleButton("trimL", {kTrimHandleWidth, kTrackHeight});
    if (ImGui::IsItemActivated())
      app.pushUndoSnapshot();
    if (ImGui::IsItemActive() &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
      double deltaSec =
          ImGui::GetIO().MouseDelta.x / pxPerSec * clip.speed();
      clip.moveStart(deltaSec);
    }
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

    ImGui::SetCursorScreenPos({x + w - kTrimHandleWidth, trackY});
    ImGui::InvisibleButton("trimR", {kTrimHandleWidth, kTrackHeight});
    if (ImGui::IsItemActivated())
      app.pushUndoSnapshot();
    if (ImGui::IsItemActive() &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
      double deltaSec =
          ImGui::GetIO().MouseDelta.x / pxPerSec * clip.speed();
      clip.moveEnd(deltaSec);
    }
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

    ImGui::SetCursorScreenPos({x, trackY});

    bool selected = (ui.selectedClipIndex == i);
    ImVec4 col = selected ? ImVec4(0.28f, 0.44f, 0.78f, 1.0f)
                          : ImVec4(0.17f, 0.17f, 0.20f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Button, col);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, col);
    ImGui::Button(clip.displayName().c_str(), {w, kTrackHeight});
    ImGui::PopStyleColor(2);
    if (ImGui::IsItemClicked())
      ui.selectedClipIndex = i;

    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
      ImGui::SetDragDropPayload("VE_CLIP_INDEX", &i, sizeof(int));
      ImGui::Text("Move %s", clip.displayName().c_str());
      ImGui::EndDragDropSource();
    }
    if (ImGui::BeginDragDropTarget()) {
      if (const ImGuiPayload *payload =
              ImGui::AcceptDragDropPayload("VE_CLIP_INDEX")) {
        int fromIndex = *static_cast<const int *>(payload->Data);
        app.pushUndoSnapshot();
        timeline.reorder(fromIndex, i);
        ui.selectedClipIndex = i;
      }
      ImGui::EndDragDropTarget();
    }

    dl->AddRectFilled({x, trackY},
                      {x + kTrimHandleWidth, trackY + kTrackHeight},
                      IM_COL32(255, 255, 255, 50));
    dl->AddRectFilled({x + w - kTrimHandleWidth, trackY},
                      {x + w, trackY + kTrackHeight},
                      IM_COL32(255, 255, 255, 50));

    ImGui::PopID();
    x += w + 4.f;
  }

  float contentEndX = x;
  float playheadX =
      origin.x + static_cast<float>(ui.playheadSec) * pxPerSec;
  dl->AddLine({playheadX, origin.y},
              {playheadX, origin.y + kRulerHeight + kTrackHeight},
              IM_COL32(235, 70, 70, 255), 2.0f);

  // Scrub by dragging the ruler row (the "top strip").
  ImGui::SetCursorScreenPos(origin);
  float scrubWidth = std::max(contentEndX - origin.x,
                              ImGui::GetContentRegionAvail().x);
  ImGui::InvisibleButton("##ruler_scrub", {scrubWidth, kRulerHeight});
  if (ImGui::IsItemActive() &&
      (ImGui::IsMouseDragging(ImGuiMouseButton_Left) ||
       ImGui::IsItemClicked())) {
    float mx = ImGui::GetIO().MousePos.x - origin.x;
    ui.playheadSec =
        std::clamp(static_cast<double>(mx / pxPerSec), 0.0, total);
    ui.isPlaying = false;
  }

  ImGui::EndChild();
}

} // namespace

void TimelinePanel::draw(Application &app) {
  drawToolbar(app);
  ImGui::Separator();
  drawRulerAndStrip(app);

  ImGui::TextDisabled(
      "Drag the top strip to scrub \xC2\xB7 drag a clip to reorder "
      "\xC2\xB7 drag clip edges to trim \xC2\xB7 "
      "Split cuts at the playhead \xC2\xB7 total %s",
      formatTime(app.project().timeline().totalDurationSec())
          .c_str());
}

} // namespace ve
