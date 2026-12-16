#include <omega_editor/ui/style.hpp>
#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/ui/visualization_colors.hpp>

#include <imgui.h>

namespace omega_editor::style
{

namespace palette
{

inline ImVec4 from_hex(uint32_t hex, float alpha = 1.0f)
{
    return ImVec4(static_cast<float>((hex >> 16) & 0xFF) / 255.0f, static_cast<float>((hex >> 8) & 0xFF) / 255.0f,
                  static_cast<float>(hex & 0xFF) / 255.0f, alpha);
}

// Surfaces
inline const ImVec4 background = from_hex(0x141619);
inline const ImVec4 panel = from_hex(0x1B1E22);
inline const ImVec4 surface = from_hex(0x23262B);
inline const ImVec4 elevated = from_hex(0x2B2F35);
inline const ImVec4 hovered = from_hex(0x343940);
inline const ImVec4 active = from_hex(0x3E454E);

// Borders
inline const ImVec4 border = from_hex(0x363B43);
inline const ImVec4 border_strong = from_hex(0x494F59);
inline const ImVec4 separator = from_hex(0x30343A);

// Typography
inline const ImVec4 text = from_hex(0xE1E4E9);
inline const ImVec4 text_secondary = from_hex(0xA0A7B2);
inline const ImVec4 text_disabled = from_hex(0x626973);

// Accent
inline const ImVec4 accent = from_hex(0xD6A653);
inline const ImVec4 accent_hovered = from_hex(0xFABD49);
inline const ImVec4 accent_active = from_hex(0xB88B42);

// Selection
inline const ImVec4 selection = from_hex(0x55432B);
inline const ImVec4 selection_active = from_hex(0x695233);
inline const ImVec4 selection_dimmed = from_hex(0x463924);

// Miscellaneous
inline const ImVec4 transparent = from_hex(0x000000, 0.0f);

} // namespace palette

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
    style.WindowBorderSize = 0.0f;
    style.WindowBorderHoverPadding = 4.0f;
    style.WindowMinSize = ImVec2(32.0f, 32.0f);
    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
    style.WindowMenuButtonPosition = ImGuiDir_Left;

    // =========================================================
    // Child windows
    // =========================================================
    style.ChildRounding = 5.0f;
    style.ChildBorderSize = 1.0f;

    // =========================================================
    // Popups
    // =========================================================
    style.PopupRounding = 6.0f;
    style.PopupBorderSize = 1.0f;

    // =========================================================
    // Frames and widgets
    // =========================================================
    style.FramePadding = ImVec2(8.0f, 4.0f);
    style.FrameRounding = 5.0f;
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
    style.ScrollbarRounding = 5.0f;
    style.ScrollbarPadding = 2.0f;

    // =========================================================
    // Sliders and grabs
    // =========================================================
    style.GrabMinSize = 10.0f;
    style.GrabRounding = 5.0f;
    style.LogSliderDeadzone = 4.0f;

    // =========================================================
    // Images
    // =========================================================
    style.ImageBorderSize = 0.0f;

    // =========================================================
    // Tabs
    // =========================================================
    style.TabRounding = 5.0f;
    style.TabBorderSize = 0.0f;
    style.TabMinWidthBase = 0.0f;
    style.TabMinWidthShrink = 0.0f;
    style.TabCloseButtonMinWidthSelected = -1.0f;
    style.TabCloseButtonMinWidthUnselected = 0.0f;
    style.TabBarBorderSize = 1.0f;
    style.TabBarOverlineSize = 2.0f;

    // =========================================================
    // Selectables
    // =========================================================
    style.SelectableRounding = 5.0f;
    style.MenuItemRounding = 5.0f;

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

    style.HoverFlagsForTooltipMouse =
        ImGuiHoveredFlags_Stationary | ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_AllowWhenDisabled;
    style.HoverFlagsForTooltipNav = ImGuiHoveredFlags_DelayNormal | ImGuiHoveredFlags_AllowWhenDisabled;

    // =========================================================
    // Colors
    // =========================================================
    auto& colors = style.Colors;

    // Text
    colors[ImGuiCol_Text] = palette::text;
    colors[ImGuiCol_TextDisabled] = palette::text_disabled;
    colors[ImGuiCol_TextLink] = palette::accent;
    colors[ImGuiCol_TextSelectedBg] = ImVec4(palette::accent.x, palette::accent.y, palette::accent.z, 0.30f);

    // Windows
    colors[ImGuiCol_WindowBg] = palette::panel;
    colors[ImGuiCol_ChildBg] = palette::transparent;
    colors[ImGuiCol_PopupBg] = palette::elevated;

    // Borders
    colors[ImGuiCol_Border] = palette::border;
    colors[ImGuiCol_BorderShadow] = palette::transparent;

    // Frames
    colors[ImGuiCol_FrameBg] = palette::surface;
    colors[ImGuiCol_FrameBgHovered] = palette::hovered;
    colors[ImGuiCol_FrameBgActive] = palette::active;

    // Window titles
    colors[ImGuiCol_TitleBg] = palette::background;
    colors[ImGuiCol_TitleBgActive] = palette::background;
    colors[ImGuiCol_TitleBgCollapsed] = palette::background;

    // Menu bar
    colors[ImGuiCol_MenuBarBg] = palette::background;

    // Scrollbars
    colors[ImGuiCol_ScrollbarBg] = palette::transparent;
    colors[ImGuiCol_ScrollbarGrab] = palette::border_strong;
    colors[ImGuiCol_ScrollbarGrabHovered] = palette::from_hex(0x606773);
    colors[ImGuiCol_ScrollbarGrabActive] = palette::from_hex(0x777F8B);

    // Checkboxes and radio buttons
    colors[ImGuiCol_CheckMark] = palette::accent_hovered;

    // Sliders
    colors[ImGuiCol_SliderGrab] = palette::accent;
    colors[ImGuiCol_SliderGrabActive] = palette::accent_hovered;

    // Buttons
    colors[ImGuiCol_Button] = palette::elevated;
    colors[ImGuiCol_ButtonHovered] = palette::hovered;
    colors[ImGuiCol_ButtonActive] = palette::active;

    // Headers, tree nodes and selectable items
    colors[ImGuiCol_Header] = palette::selection;
    colors[ImGuiCol_HeaderHovered] = palette::hovered;
    colors[ImGuiCol_HeaderActive] = palette::selection_active;

    // Separators
    colors[ImGuiCol_Separator] = palette::separator;
    colors[ImGuiCol_SeparatorHovered] = palette::accent;
    colors[ImGuiCol_SeparatorActive] = palette::accent_hovered;

    // Window resize grips
    colors[ImGuiCol_ResizeGrip] = palette::from_hex(0x494F59, 0.40f);
    colors[ImGuiCol_ResizeGripHovered] = palette::accent;
    colors[ImGuiCol_ResizeGripActive] = palette::accent_hovered;

    // Text input
    colors[ImGuiCol_InputTextCursor] = palette::text;

    // Tabs
    colors[ImGuiCol_Tab] = palette::from_hex(0x181B1F);
    colors[ImGuiCol_TabHovered] = palette::from_hex(0x2E343C);
    colors[ImGuiCol_TabSelected] = palette::from_hex(0x23262B);
    colors[ImGuiCol_TabSelectedOverline] = palette::accent;

    colors[ImGuiCol_TabDimmed] = palette::from_hex(0x141619);
    colors[ImGuiCol_TabDimmedSelected] = palette::from_hex(0x1F2328);
    colors[ImGuiCol_TabDimmedSelectedOverline] = palette::border_strong;

    // Default data visualization colors
    colors[ImGuiCol_PlotLines] = visualization_colors::blue;
    colors[ImGuiCol_PlotLinesHovered] = visualization_colors::cyan;
    colors[ImGuiCol_PlotHistogram] = visualization_colors::blue;
    colors[ImGuiCol_PlotHistogramHovered] = visualization_colors::cyan;

    // Tables
    colors[ImGuiCol_TableHeaderBg] = palette::elevated;
    colors[ImGuiCol_TableBorderStrong] = palette::border;
    colors[ImGuiCol_TableBorderLight] = palette::separator;
    colors[ImGuiCol_TableRowBg] = palette::transparent;
    colors[ImGuiCol_TableRowBgAlt] = palette::from_hex(0xFFFFFF, 0.025f);

    // Drag and drop
    colors[ImGuiCol_DragDropTarget] = palette::accent_hovered;

    // Unsaved documents
    colors[ImGuiCol_UnsavedMarker] = semantic_colors::warning;

    // Keyboard and gamepad navigation
    colors[ImGuiCol_NavCursor] = palette::accent;
    colors[ImGuiCol_NavWindowingHighlight] = palette::from_hex(0xE1E4E9, 0.70f);
    colors[ImGuiCol_NavWindowingDimBg] = palette::from_hex(0x000000, 0.50f);

    // Modal windows
    colors[ImGuiCol_ModalWindowDimBg] = palette::from_hex(0x000000, 0.65f);
}

} // namespace omega_editor::style
