#include <omega_editor/layout/panel_slot.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

#include <algorithm>
#include <string>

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

float render_splitter(const char* id, const omega_editor::PanelBounds& bounds, bool resize_width,
                      bool highlight_max_edge)
{
    if (bounds.width <= 0.0f || bounds.height <= 0.0f)
        return 0.0f;

    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
                                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                                       ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing;

    ImGui::SetNextWindowPos(ImVec2(bounds.x, bounds.y), ImGuiCond_Always);

    ImGui::SetNextWindowSize(ImVec2(bounds.width, bounds.height), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    float delta = 0.0f;

    if (ImGui::Begin(id, nullptr, flags))
    {
        ImGui::InvisibleButton("##Splitter", ImVec2(bounds.width, bounds.height));

        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        if (hovered || active)
        {
            ImGui::SetMouseCursor(resize_width ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_ResizeNS);

            const ImVec2 min = ImGui::GetItemRectMin();
            const ImVec2 max = ImGui::GetItemRectMax();

            const ImU32 color = ImGui::GetColorU32(active ? ImGuiCol_SeparatorActive : ImGuiCol_SeparatorHovered);

            ImDrawList* draw = ImGui::GetWindowDrawList();

            constexpr float thickness = 1.0f;

            if (resize_width)
            {
                const float x = highlight_max_edge ? max.x - thickness : min.x;

                draw->AddRectFilled(ImVec2(x, min.y), ImVec2(x + thickness, max.y), color);
            }
            else
            {
                const float y = highlight_max_edge ? max.y - thickness : min.y;

                draw->AddRectFilled(ImVec2(min.x, y), ImVec2(max.x, y + thickness), color);
            }
        }

        // Ignore mouse movement from before the initial press
        if (active && !ImGui::IsItemActivated())
        {
            const ImVec2 mouse_delta = ImGui::GetIO().MouseDelta;
            delta = resize_width ? mouse_delta.x : mouse_delta.y;
        }
    }

    ImGui::End();

    ImGui::PopStyleVar(4);

    return delta;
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
    {
        m_size.width.size = clamp_ratio(m_size.width.size, m_size.width);
    }

    if (resize_height)
    {
        m_size.height.size = clamp_ratio(m_size.height.size, m_size.height);
    }

    // Fill the available region along non-resizable axes
    const float width_ratio = resize_width ? m_size.width.size : 1.0f;
    const float height_ratio = resize_height ? m_size.height.size : 1.0f;
    const ImVec2 window_size{available_size.x * width_ratio, available_size.y * height_ratio};

    // Anchor relative to the available region
    const ImVec2 window_pos{available_pos.x + available_size.x * pivot.x, available_pos.y + available_size.y * pivot.y};

    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, pivot);

    ImGui::SetNextWindowSize(window_size, ImGuiCond_Always);

    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                       ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::PushFont(Fonts::semibold(), 0.0f);

    const bool visible = ImGui::Begin(title, nullptr, flags);

    ImGui::PushFont(Fonts::regular(), 0.0f);

    return visible;
}

void PanelSlot::end(const char* title)
{
    const ImVec2 position = ImGui::GetWindowPos();
    const ImVec2 size = ImGui::GetWindowSize();
    m_bounds = {position.x, position.y, size.x, size.y};

    ImGui::PopFont();

    const float title_height = ImGui::GetFrameHeight();

    ImGui::End();

    ImGui::PopFont();

    render_splitters(title, title_height);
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

void PanelSlot::render_splitters(const char* title, float title_height)
{
    const ImVec2 pivot = anchor_pivot(m_anchor);

    const float hit_width = std::min(splitter_hit_size, m_bounds.width);
    const float hit_height = std::min(splitter_hit_size, m_bounds.height);

    // Horizontal resizing through an internal vertical splitter
    if (uses_width(m_anchor) && m_available.width > 0.0f)
    {
        const bool anchored_left = pivot.x == 0.0f;

        const PanelBounds splitter_bounds{.x = anchored_left ? m_bounds.x + m_bounds.width - hit_width : m_bounds.x,
                                          .y = m_bounds.y + title_height,
                                          .width = hit_width,
                                          .height = std::max(0.0f, m_bounds.height - title_height)};

        const std::string id = std::string("##PanelSplitterX/") + title;
        const float delta = render_splitter(id.c_str(), splitter_bounds, true, anchored_left);
        if (delta != 0.0f)
        {
            const float direction = anchored_left ? 1.0f : -1.0f;

            m_size.width.size = clamp_ratio(m_size.width.size + direction * delta / m_available.width, m_size.width);
        }
    }

    // Vertical resizing through an internal horizontal splitter
    if (uses_height(m_anchor) && m_available.height > 0.0f)
    {
        const bool anchored_top = pivot.y == 0.0f;

        const PanelBounds splitter_bounds{.x = m_bounds.x,
                                          .y = anchored_top ? m_bounds.y + m_bounds.height - hit_height : m_bounds.y,
                                          .width = m_bounds.width,
                                          .height = hit_height};

        const std::string id = std::string("##PanelSplitterY/") + title;
        const float delta = render_splitter(id.c_str(), splitter_bounds, false, anchored_top);
        if (delta != 0.0f)
        {
            const float direction = anchored_top ? 1.0f : -1.0f;

            m_size.height.size =
                clamp_ratio(m_size.height.size + direction * delta / m_available.height, m_size.height);
        }
    }
}

} // namespace omega_editor
