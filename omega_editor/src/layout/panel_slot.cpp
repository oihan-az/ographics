#include <omega_editor/layout/panel_slot.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

#include <algorithm>

namespace
{

bool uses_width(omega_editor::PanelAnchor anchor)
{
    using omega_editor::PanelAnchor;

    return anchor != PanelAnchor::Top && anchor != PanelAnchor::Bottom;
}

bool uses_height(omega_editor::PanelAnchor anchor)
{
    using omega_editor::PanelAnchor;

    return anchor != PanelAnchor::Left && anchor != PanelAnchor::Right;
}

ImVec2 anchor_pivot(omega_editor::PanelAnchor anchor)
{
    using omega_editor::PanelAnchor;

    switch (anchor)
    {
    case PanelAnchor::Left:
    case PanelAnchor::Top:
    case PanelAnchor::TopLeft:
        return ImVec2(0.0f, 0.0f);

    case PanelAnchor::Right:
    case PanelAnchor::TopRight:
        return ImVec2(1.0f, 0.0f);

    case PanelAnchor::Bottom:
    case PanelAnchor::BottomLeft:
        return ImVec2(0.0f, 1.0f);

    case PanelAnchor::BottomRight:
        return ImVec2(1.0f, 1.0f);
    }

    return ImVec2(0.0f, 0.0f);
}

float clamp_ratio(float value, const omega_editor::PanelDimension& dimension)
{
    const float min = std::clamp(dimension.min, 0.0f, 1.0f);
    const float max = std::clamp(dimension.max, min, 1.0f);

    return std::clamp(value, min, max);
}

} // namespace

namespace omega_editor
{

PanelSlot::PanelSlot(PanelAnchor anchor, PanelSize size) : m_anchor(anchor), m_size(size) {}

bool PanelSlot::begin(const char* title, const PanelBounds& available)
{
    m_available = available;

    const ImVec2 available_pos(available.x, available.y);
    const ImVec2 available_size(available.width, available.height);

    const ImVec2 pivot = anchor_pivot(m_anchor);

    const bool resize_width = uses_width(m_anchor);
    const bool resize_height = uses_height(m_anchor);

    // Clamp the dimensions used by this anchor
    if (resize_width)
        m_size.width.size = clamp_ratio(m_size.width.size, m_size.width);

    if (resize_height)
        m_size.height.size = clamp_ratio(m_size.height.size, m_size.height);

    // Fill the available region along non-resizable axes
    const float width_ratio = resize_width ? m_size.width.size : 1.0f;
    const float height_ratio = resize_height ? m_size.height.size : 1.0f;

    const ImVec2 window_size(available_size.x * width_ratio, available_size.y * height_ratio);

    // Anchor relative to the available region
    const ImVec2 window_pos(available_pos.x + available_size.x * pivot.x, available_pos.y + available_size.y * pivot.y);

    // Calculate resizing constraints
    const float min_width_ratio = std::clamp(m_size.width.min, 0.0f, 1.0f);
    const float max_width_ratio = std::clamp(m_size.width.max, min_width_ratio, 1.0f);

    const float min_height_ratio = std::clamp(m_size.height.min, 0.0f, 1.0f);
    const float max_height_ratio = std::clamp(m_size.height.max, min_height_ratio, 1.0f);

    const float min_width = resize_width ? available_size.x * min_width_ratio : available_size.x;
    const float max_width = resize_width ? available_size.x * max_width_ratio : available_size.x;

    const float min_height = resize_height ? available_size.y * min_height_ratio : available_size.y;
    const float max_height = resize_height ? available_size.y * max_height_ratio : available_size.y;

    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, pivot);
    ImGui::SetNextWindowSize(window_size, ImGuiCond_Always);

    ImGui::SetNextWindowSizeConstraints(ImVec2(min_width, min_height), ImVec2(max_width, max_height));

    ImGui::PushFont(Fonts::semibold(), 0.0f);
    const bool visible = ImGui::Begin(title, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
    ImGui::PushFont(Fonts::regular(), 0.0f);

    return visible;
}

void PanelSlot::end()
{
    const ImVec2 window_size = ImGui::GetWindowSize();

    // Remember user resizing relative to the available region
    if (uses_width(m_anchor) && m_available.width > 0.0f)
        m_size.width.size = clamp_ratio(window_size.x / m_available.width, m_size.width);

    if (uses_height(m_anchor) && m_available.height > 0.0f)
        m_size.height.size = clamp_ratio(window_size.y / m_available.height, m_size.height);

    const ImVec2 position = ImGui::GetWindowPos();
    m_bounds = {position.x, position.y, window_size.x, window_size.y};

    ImGui::PopFont();
    ImGui::End();
    ImGui::PopFont();
}

PanelAnchor PanelSlot::anchor() const
{
    return m_anchor;
}

float PanelSlot::width_ratio() const
{
    return uses_width(m_anchor) ? m_size.width.size : 1.0f;
}

float PanelSlot::height_ratio() const
{
    return uses_height(m_anchor) ? m_size.height.size : 1.0f;
}

const PanelBounds& PanelSlot::bounds() const
{
    return m_bounds;
}

} // namespace omega_editor