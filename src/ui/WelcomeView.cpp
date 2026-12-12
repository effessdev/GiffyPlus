#include "ui/WelcomeView.h"
#include "app/Application.h"
#include <SDL3/SDL_dialog.h>
#include <imgui.h>

namespace ve {

namespace {

void onOpenVideoChosen(void *userdata, const char *const *filelist,
                       int) {
  auto *app = static_cast<Application *>(userdata);
  if (filelist && filelist[0])
    app->openVideoFile(filelist[0]);
}

void centeredText(float availWidth, const char *text) {
  float w = ImGui::CalcTextSize(text).x;
  ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                       (availWidth - w) * 0.5f);
  ImGui::TextUnformatted(text);
}

} // namespace

void WelcomeView::draw(Application &app) {
  ImVec2 avail = ImGui::GetContentRegionAvail();
  ImGui::Dummy(ImVec2(0, avail.y * 0.28f));

  // A simple drawn mark stands in for a real icon/emoji glyph, since
  // the default ImGui font has no icon/emoji coverage - swapping in
  // an icon font (e.g. a small custom glyph range) would be the real
  // fix.
  ImVec2 iconCenter = {ImGui::GetWindowPos().x +
                           ImGui::GetCursorPosX() + avail.x * 0.5f,
                       ImGui::GetWindowPos().y +
                           ImGui::GetCursorPosY() + 28.f};
  ImDrawList *dl = ImGui::GetWindowDrawList();
  dl->AddRectFilled({iconCenter.x - 26, iconCenter.y - 26},
                    {iconCenter.x + 26, iconCenter.y + 26},
                    IM_COL32(130, 100, 235, 255), 10.f);
  dl->AddTriangleFilled({iconCenter.x - 8, iconCenter.y - 13},
                        {iconCenter.x - 8, iconCenter.y + 13},
                        {iconCenter.x + 15, iconCenter.y},
                        IM_COL32(255, 255, 255, 255));
  ImGui::Dummy(ImVec2(0, 64));

  ImGui::SetWindowFontScale(1.4f);
  centeredText(avail.x, "Welcome to GiffyPlus");
  ImGui::SetWindowFontScale(1.0f);

  ImGui::Dummy(ImVec2(0, 6));
  ImGui::PushStyleColor(
      ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
  centeredText(avail.x, "Drag & Drop Video Here");
  ImGui::PopStyleColor();

  ImGui::Dummy(ImVec2(0, 20));

  const float buttonW = 140.f, spacing = 12.f;
  float rowW = buttonW * 2 + spacing;
  ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                       (avail.x - rowW) * 0.5f);

  if (ImGui::Button("Open file", ImVec2(buttonW, 0))) {
    SDL_ShowOpenFileDialog(onOpenVideoChosen, &app, app.window(),
                           nullptr, 0, nullptr, false);
  }
  ImGui::SameLine(0, spacing);
  if (ImGui::Button("Record screen", ImVec2(buttonW, 0))) {
    app.startRecording();
  }

  ImGui::Dummy(ImVec2(0, 14));
  const char *cursorLabel = "Capture cursor";
  float checkboxBlockW = ImGui::GetFrameHeight() +
                         ImGui::GetStyle().ItemInnerSpacing.x +
                         ImGui::CalcTextSize(cursorLabel).x;
  ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                       (avail.x - checkboxBlockW) * 0.5f);
  ImGui::Checkbox(cursorLabel, &app.ui().captureCursor);

  if (!app.recorder().canRecord()) {
    ImGui::Dummy(ImVec2(0, 8));
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
    centeredText(
        avail.x,
        "Screen recording isn't available on this OS build yet.");
    ImGui::PopStyleColor();
  }
}

} // namespace ve
