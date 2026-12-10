#include <omega_editor/ui/style.hpp>

#include <imgui.h>

namespace omega_editor::Style
{

void apply(ImGuiStyle& style)
{
    // =========================================================
    // Opacity
    // =========================================================

    style.Alpha = 1.0f;
    style.DisabledAlpha = 0.50f;

    // =========================================================
    // Windows
    // =========================================================

    style.WindowPadding = ImVec2(10.0f, 8.0f);
    style.WindowRounding = 0.0f;
    style.WindowBorderSize = 1.0f;
    style.WindowBorderHoverPadding = 4.0f;
    style.WindowMinSize = ImVec2(32.0f, 32.0f);
    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
    style.WindowMenuButtonPosition = ImGuiDir_Left;

    // =========================================================
    // Child windows
    // =========================================================

    style.ChildRounding = 0.0f;
    style.ChildBorderSize = 1.0f;

    // =========================================================
    // Popups
    // =========================================================

    style.PopupRounding = 5.0f;
    style.PopupBorderSize = 1.0f;

    // =========================================================
    // Frames and widgets
    // =========================================================

    style.FramePadding = ImVec2(8.0f, 4.0f);
    style.FrameRounding = 3.0f;
    style.FrameBorderSize = 0.0f;

    style.ItemSpacing = ImVec2(8.0f, 5.0f);
    style.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
    style.CellPadding = ImVec2(8.0f, 5.0f);
    style.TouchExtraPadding = ImVec2(0.0f, 0.0f);

    style.IndentSpacing = 18.0f;
    style.ColumnsMinSpacing = 8.0f;

    // =========================================================
    // Scrollbars
    // =========================================================

    style.ScrollbarSize = 12.0f;
    style.ScrollbarRounding = 4.0f;
    style.ScrollbarPadding = 2.0f;

    // =========================================================
    // Sliders and grabs
    // =========================================================

    style.GrabMinSize = 10.0f;
    style.GrabRounding = 3.0f;
    style.LogSliderDeadzone = 4.0f;

    // =========================================================
    // Images
    // =========================================================

    style.ImageBorderSize = 0.0f;

    // =========================================================
    // Tabs
    // =========================================================

    style.TabRounding = 0.0f;
    style.TabBorderSize = 0.0f;
    style.TabMinWidthBase = 0.0f;
    style.TabMinWidthShrink = 0.0f;
    style.TabCloseButtonMinWidthSelected = -1.0f;
    style.TabCloseButtonMinWidthUnselected = 0.0f;
    style.TabBarBorderSize = 1.0f;
    style.TabBarOverlineSize = 2.0f;

    // =========================================================
    // Tables
    // =========================================================

    style.TableAngledHeadersAngle = 0.610865f;
    style.TableAngledHeadersTextAlign = ImVec2(0.5f, 0.0f);

    // =========================================================
    // Alignment
    // =========================================================

    style.ColorButtonPosition = ImGuiDir_Right;
    style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
    style.SelectableTextAlign = ImVec2(0.0f, 0.5f);

    // =========================================================
    // Separators
    // =========================================================

    style.SeparatorTextBorderSize = 1.0f;
    style.SeparatorTextAlign = ImVec2(0.0f, 0.5f);
    style.SeparatorTextPadding = ImVec2(10.0f, 4.0f);

    // =========================================================
    // Display
    // =========================================================

    style.DisplayWindowPadding = ImVec2(16.0f, 16.0f);
    style.DisplaySafeAreaPadding = ImVec2(4.0f, 4.0f);

    style.MouseCursorScale = 1.0f;

    // =========================================================
    // Rendering quality
    // =========================================================

    style.AntiAliasedLines = true;
    style.AntiAliasedLinesUseTex = true;
    style.AntiAliasedFill = true;

    style.CurveTessellationTol = 1.25f;
    style.CircleTessellationMaxError = 0.30f;

    // =========================================================
    // Interaction behavior
    // =========================================================

    style.HoverStationaryDelay = 0.15f;
    style.HoverDelayShort = 0.20f;
    style.HoverDelayNormal = 0.45f;

    style.HoverFlagsForTooltipMouse = ImGuiHoveredFlags_Stationary | ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_AllowWhenDisabled;
    style.HoverFlagsForTooltipNav = ImGuiHoveredFlags_DelayNormal | ImGuiHoveredFlags_AllowWhenDisabled;

    // =========================================================
    // Colors
    // =========================================================

    auto& colors = style.Colors;

    // Text
    colors[ImGuiCol_Text] = Colors::Text;
    colors[ImGuiCol_TextDisabled] = Colors::TextDisabled;
    colors[ImGuiCol_TextLink] = Colors::Accent;
    colors[ImGuiCol_TextSelectedBg] = Colors::from_hex(0x7299D9, 0.30f);

    // Windows
    colors[ImGuiCol_WindowBg] = Colors::Panel;
    colors[ImGuiCol_ChildBg] = Colors::Transparent;
    colors[ImGuiCol_PopupBg] = Colors::Elevated;

    // Borders
    colors[ImGuiCol_Border] = Colors::Border;
    colors[ImGuiCol_BorderShadow] = Colors::Transparent;

    // Frames
    colors[ImGuiCol_FrameBg] = Colors::Surface;
    colors[ImGuiCol_FrameBgHovered] = Colors::Hovered;
    colors[ImGuiCol_FrameBgActive] = Colors::Active;

    // Window titles
    colors[ImGuiCol_TitleBg] = Colors::Background;
    colors[ImGuiCol_TitleBgActive] = Colors::Surface;
    colors[ImGuiCol_TitleBgCollapsed] = Colors::Background;

    // Menu bar
    colors[ImGuiCol_MenuBarBg] = Colors::Background;

    // Scrollbars
    colors[ImGuiCol_ScrollbarBg] = Colors::Transparent;
    colors[ImGuiCol_ScrollbarGrab] = Colors::BorderStrong;
    colors[ImGuiCol_ScrollbarGrabHovered] = Colors::from_hex(0x606773);
    colors[ImGuiCol_ScrollbarGrabActive] = Colors::from_hex(0x777F8B);

    // Checkboxes and radio buttons
    colors[ImGuiCol_CheckMark] = Colors::AccentHovered;

    // Sliders
    colors[ImGuiCol_SliderGrab] = Colors::Accent;
    colors[ImGuiCol_SliderGrabActive] = Colors::AccentHovered;

    // Buttons
    colors[ImGuiCol_Button] = Colors::Elevated;
    colors[ImGuiCol_ButtonHovered] = Colors::Hovered;
    colors[ImGuiCol_ButtonActive] = Colors::Active;

    // Headers, tree nodes and selectable items
    colors[ImGuiCol_Header] = Colors::Selection;
    colors[ImGuiCol_HeaderHovered] = Colors::Hovered;
    colors[ImGuiCol_HeaderActive] = Colors::SelectionActive;

    // Separators
    colors[ImGuiCol_Separator] = Colors::Separator;
    colors[ImGuiCol_SeparatorHovered] = Colors::Accent;
    colors[ImGuiCol_SeparatorActive] = Colors::AccentHovered;

    // Window resize grips
    colors[ImGuiCol_ResizeGrip] = Colors::from_hex(0x494F59, 0.40f);
    colors[ImGuiCol_ResizeGripHovered] = Colors::Accent;
    colors[ImGuiCol_ResizeGripActive] = Colors::AccentHovered;

    // Text input
    colors[ImGuiCol_InputTextCursor] = Colors::Text;

    // Tabs
    colors[ImGuiCol_Tab] = Colors::from_hex(0x181B1F);
    colors[ImGuiCol_TabHovered] = Colors::from_hex(0x2E343C);
    colors[ImGuiCol_TabSelected] = Colors::from_hex(0x23262B);
    colors[ImGuiCol_TabSelectedOverline] = Colors::Accent;

    colors[ImGuiCol_TabDimmed] = Colors::from_hex(0x141619);
    colors[ImGuiCol_TabDimmedSelected] = Colors::from_hex(0x1F2328);
    colors[ImGuiCol_TabDimmedSelectedOverline] = Colors::BorderStrong;

    // Plots
    colors[ImGuiCol_PlotLines] = Colors::Accent;
    colors[ImGuiCol_PlotLinesHovered] = Colors::AccentHovered;
    colors[ImGuiCol_PlotHistogram] = Colors::Accent;
    colors[ImGuiCol_PlotHistogramHovered] = Colors::AccentHovered;

    // Tables
    colors[ImGuiCol_TableHeaderBg] = Colors::Elevated;
    colors[ImGuiCol_TableBorderStrong] = Colors::Border;
    colors[ImGuiCol_TableBorderLight] = Colors::Separator;
    colors[ImGuiCol_TableRowBg] = Colors::Transparent;
    colors[ImGuiCol_TableRowBgAlt] = Colors::from_hex(0xFFFFFF, 0.025f);

    // Drag and drop
    colors[ImGuiCol_DragDropTarget] = Colors::AccentHovered;

    // Unsaved documents
    colors[ImGuiCol_UnsavedMarker] = Colors::Warning;

    // Keyboard and gamepad navigation
    colors[ImGuiCol_NavCursor] = Colors::Accent;
    colors[ImGuiCol_NavWindowingHighlight] = Colors::from_hex(0xE1E4E9, 0.70f);
    colors[ImGuiCol_NavWindowingDimBg] = Colors::from_hex(0x000000, 0.50f);

    // Modal windows
    colors[ImGuiCol_ModalWindowDimBg] = Colors::from_hex(0x000000, 0.65f);
}

} // namespace omega_editor