#include "ui/Theme.h"
#include <imgui.h>

namespace ve {

void applyTheme() {
    ImGuiStyle& s = ImGui::GetStyle();

    s.WindowRounding = 8.f;
    s.ChildRounding = 8.f;
    s.FrameRounding = 6.f;
    s.GrabRounding = 6.f;
    s.ScrollbarRounding = 6.f;
    s.PopupRounding = 8.f;
    s.TabRounding = 6.f;
    s.WindowBorderSize = 0.f;
    s.ChildBorderSize = 0.f;
    s.FrameBorderSize = 0.f;
    s.PopupBorderSize = 0.f;
    s.WindowPadding = ImVec2(14, 14);
    s.FramePadding = ImVec2(10, 7);
    s.ItemSpacing = ImVec2(8, 10);
    s.ItemInnerSpacing = ImVec2(8, 6);
    s.IndentSpacing = 18.f;
    s.ScrollbarSize = 12.f;
    s.GrabMinSize = 10.f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]                  = ImVec4(0.92f, 0.92f, 0.94f, 1.00f);
    c[ImGuiCol_TextDisabled]          = ImVec4(0.52f, 0.52f, 0.56f, 1.00f);
    c[ImGuiCol_WindowBg]              = ImVec4(0.055f, 0.055f, 0.063f, 1.00f);
    c[ImGuiCol_ChildBg]               = ImVec4(0.075f, 0.075f, 0.086f, 1.00f);
    c[ImGuiCol_PopupBg]               = ImVec4(0.095f, 0.095f, 0.108f, 1.00f);
    c[ImGuiCol_Border]                = ImVec4(1.f, 1.f, 1.f, 0.06f);
    c[ImGuiCol_FrameBg]               = ImVec4(0.145f, 0.145f, 0.165f, 1.00f);
    c[ImGuiCol_FrameBgHovered]        = ImVec4(0.185f, 0.185f, 0.21f, 1.00f);
    c[ImGuiCol_FrameBgActive]         = ImVec4(0.22f, 0.22f, 0.26f, 1.00f);
    c[ImGuiCol_TitleBg]               = ImVec4(0.055f, 0.055f, 0.063f, 1.00f);
    c[ImGuiCol_TitleBgActive]         = ImVec4(0.055f, 0.055f, 0.063f, 1.00f);
    c[ImGuiCol_MenuBarBg]             = ImVec4(0.07f, 0.07f, 0.082f, 1.00f);
    c[ImGuiCol_ScrollbarBg]           = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]         = ImVec4(0.26f, 0.26f, 0.30f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(0.32f, 0.32f, 0.37f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive]   = ImVec4(0.38f, 0.38f, 0.44f, 1.00f);
    c[ImGuiCol_CheckMark]             = ImVec4(0.40f, 0.58f, 0.93f, 1.00f);
    c[ImGuiCol_SliderGrab]            = ImVec4(0.32f, 0.50f, 0.86f, 1.00f);
    c[ImGuiCol_SliderGrabActive]      = ImVec4(0.40f, 0.58f, 0.93f, 1.00f);
    c[ImGuiCol_Button]                = ImVec4(0.145f, 0.145f, 0.17f, 1.00f);
    c[ImGuiCol_ButtonHovered]         = ImVec4(0.20f, 0.20f, 0.24f, 1.00f);
    c[ImGuiCol_ButtonActive]          = ImVec4(0.25f, 0.41f, 0.73f, 1.00f);
    c[ImGuiCol_Header]                = ImVec4(0.21f, 0.34f, 0.60f, 1.00f);
    c[ImGuiCol_HeaderHovered]         = ImVec4(0.25f, 0.40f, 0.70f, 1.00f);
    c[ImGuiCol_HeaderActive]          = ImVec4(0.28f, 0.45f, 0.80f, 1.00f);
    c[ImGuiCol_Separator]             = ImVec4(1.f, 1.f, 1.f, 0.07f);
    c[ImGuiCol_SeparatorHovered]      = ImVec4(1.f, 1.f, 1.f, 0.14f);
    c[ImGuiCol_SeparatorActive]       = ImVec4(1.f, 1.f, 1.f, 0.22f);
    c[ImGuiCol_PlotLines]             = ImVec4(0.40f, 0.58f, 0.93f, 1.00f);
    c[ImGuiCol_PlotHistogram]         = ImVec4(0.40f, 0.58f, 0.93f, 1.00f);
    c[ImGuiCol_ModalWindowDimBg]      = ImVec4(0.f, 0.f, 0.f, 0.55f);
}

} // namespace ve
