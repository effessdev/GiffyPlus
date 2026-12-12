#include "ui/PreviewPanel.h"
#include "app/Application.h"
#include <algorithm>
#include <imgui.h>

namespace ve {

namespace {

// Draws a draggable rectangle (in normalized 0..1 coordinates of the
// image) over the image's on-screen bounds. Pushes one undo snapshot
// per drag (on activation, not every frame) rather than per pixel
// moved.
void dragRectOverlay(Application &app, const char *idPrefix,
                     ImVec2 imageMin, ImVec2 imageMax,
                     NormRect &rect) {
  ImDrawList *dl = ImGui::GetWindowDrawList();
  ImVec2 size = {imageMax.x - imageMin.x, imageMax.y - imageMin.y};

  ImVec2 rMin = {imageMin.x + rect.x * size.x,
                 imageMin.y + rect.y * size.y};
  ImVec2 rMax = {rMin.x + rect.w * size.x, rMin.y + rect.h * size.y};

  dl->AddRect(rMin, rMax, IM_COL32(255, 210, 0, 255), 0.f, 0, 2.0f);

  constexpr float kHandle = 10.f;

  ImGui::SetCursorScreenPos({rMin.x + kHandle, rMin.y + kHandle});
  ImGui::PushID(idPrefix);
  ImGui::InvisibleButton(
      "move", {std::max(1.f, rMax.x - rMin.x - 2 * kHandle),
               std::max(1.f, rMax.y - rMin.y - 2 * kHandle)});
  if (ImGui::IsItemActivated())
    app.pushUndoSnapshot();
  if (ImGui::IsItemActive() &&
      ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
    ImVec2 d = ImGui::GetIO().MouseDelta;
    rect.x = std::clamp(rect.x + d.x / size.x, 0.f, 1.f - rect.w);
    rect.y = std::clamp(rect.y + d.y / size.y, 0.f, 1.f - rect.h);
  }

  struct Corner {
    const char *id;
    ImVec2 pos;
    bool fixX, fixY;
  };
  Corner corners[4] = {
      {"tl", rMin, false, false},
      {"tr", {rMax.x, rMin.y}, true, false},
      {"bl", {rMin.x, rMax.y}, false, true},
      {"br", rMax, true, true},
  };
  for (auto &cn : corners) {
    ImGui::SetCursorScreenPos(
        {cn.pos.x - kHandle * 0.5f, cn.pos.y - kHandle * 0.5f});
    ImGui::InvisibleButton(cn.id, {kHandle, kHandle});
    dl->AddRectFilled(
        {cn.pos.x - kHandle * 0.5f, cn.pos.y - kHandle * 0.5f},
        {cn.pos.x + kHandle * 0.5f, cn.pos.y + kHandle * 0.5f},
        IM_COL32(255, 210, 0, 255));
    if (ImGui::IsItemActivated())
      app.pushUndoSnapshot();
    if (ImGui::IsItemActive() &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
      ImVec2 d = ImGui::GetIO().MouseDelta;
      float dxN = d.x / size.x, dyN = d.y / size.y;
      float left = rect.x, top = rect.y, right = rect.x + rect.w,
            bottom = rect.y + rect.h;
      if (cn.fixX)
        right = std::clamp(right + dxN, left + 0.05f, 1.f);
      else
        left = std::clamp(left + dxN, 0.f, right - 0.05f);
      if (cn.fixY)
        bottom = std::clamp(bottom + dyN, top + 0.05f, 1.f);
      else
        top = std::clamp(top + dyN, 0.f, bottom - 0.05f);
      rect.x = left;
      rect.y = top;
      rect.w = right - left;
      rect.h = bottom - top;
    }
  }
  ImGui::PopID();
}

} // namespace

void PreviewPanel::draw(Application &app) {
  UiState &ui = app.ui();
  ImVec2 avail = ImGui::GetContentRegionAvail();
  if (avail.x < 2.f || avail.y < 2.f)
    return;

  const CanvasSettings &canvas = app.project().canvas();
  float aspect = (canvas.width > 0 && canvas.height > 0)
                     ? static_cast<float>(canvas.width) /
                           static_cast<float>(canvas.height)
                     : 16.f / 9.f;

  ImVec2 imgSize = avail.x / aspect <= avail.y
                       ? ImVec2{avail.x, avail.x / aspect}
                       : ImVec2{avail.y * aspect, avail.y};
  ImVec2 padding = {(avail.x - imgSize.x) * 0.5f,
                    (avail.y - imgSize.y) * 0.5f};
  ImGui::SetCursorPos({ImGui::GetCursorPos().x + padding.x,
                       ImGui::GetCursorPos().y + padding.y});

  ImVec2 imgMin = ImGui::GetCursorScreenPos();
  ImVec2 imgMax = {imgMin.x + imgSize.x, imgMin.y + imgSize.y};

  if (app.previewTexture()) {
    ImGui::Image(reinterpret_cast<ImTextureID>(app.previewTexture()),
                 imgSize);
  } else {
    ImGui::Dummy(imgSize);
  }

  if (ui.dragMode == PreviewDragMode::CanvasCrop) {
    dragRectOverlay(app, "canvas_crop", imgMin, imgMax,
                    app.project().canvas().region);
  } else if (ui.selectedClipIndex >= 0 &&
             ui.selectedClipIndex <
                 static_cast<int>(
                     app.project().timeline().clips().size())) {
    Clip &clip =
        app.project().timeline().clips()[ui.selectedClipIndex];
    Transform &xf = clip.transform();

    ImGui::SetCursorScreenPos(imgMin);
    ImGui::InvisibleButton("clip_pan_zoom", imgSize);
    if (ImGui::IsItemActivated())
      app.pushUndoSnapshot();
    if (ImGui::IsItemActive() &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
      ImVec2 d = ImGui::GetIO().MouseDelta;
      xf.panX = std::clamp(xf.panX + d.x / imgSize.x, -1.f, 1.f);
      xf.panY = std::clamp(xf.panY + d.y / imgSize.y, -1.f, 1.f);
    }
    if (ImGui::IsItemHovered()) {
      float wheel = ImGui::GetIO().MouseWheel;
      if (wheel != 0.f) {
        app.pushUndoSnapshot();
        xf.zoom =
            std::clamp(xf.zoom * (1.f + wheel * 0.1f), 0.2f, 5.f);
      }
    }
  } else {
    ImGui::SetCursorScreenPos(imgMin);
    ImGui::Dummy(imgSize);
  }
}

} // namespace ve
