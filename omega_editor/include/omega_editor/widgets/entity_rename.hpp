#ifndef OMEGA_EDITOR_ENTITY_RENAME_HPP
#define OMEGA_EDITOR_ENTITY_RENAME_HPP

#include <omega/core/name/entity_name.hpp>

#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>
#include <imgui_stdlib.h>

#include <optional>
#include <string>
#include <utility>

namespace omega_editor::widgets
{

class EntityRename
{
  public:
    void begin(omega::Entity entity, const omega::ComponentSystem& components)
    {
        m_entity = entity;

        m_original = entity_display_name(entity, components);
        m_value = m_original;

        m_focus_requested = true;
    }

    void cancel()
    {
        m_entity.reset();
        m_focus_requested = false;
    }

    bool active() const
    {
        return m_entity.has_value();
    }

    bool active(omega::Entity entity) const
    {
        return m_entity && *m_entity == entity;
    }

    bool render(omega::ComponentSystem& components, float width)
    {
        if (!m_entity)
            return false;

        const Fonts::ScopedFont font(Fonts::medium());

        if (std::exchange(m_focus_requested, false))
            ImGui::SetKeyboardFocusHere();

        ImGui::SetNextItemWidth(width);

        const bool confirmed = ImGui::InputText("##EntityRename", &m_value, ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);

        // Cancel without modifying the component
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            cancel();

            return false;
        }

        // Apply the requested name only when confirmed
        if (confirmed)
        {
            bool changed = false;

            if (m_value != m_original)
            {
                changed = set_entity_name(*m_entity, components, std::move(m_value));
            }

            cancel();

            return changed;
        }

        // Losing focus discards unconfirmed changes
        if (ImGui::IsItemDeactivated())
            cancel();

        return false;
    }

  private:
    std::optional<omega::Entity> m_entity;

    std::string m_original;
    std::string m_value;

    bool m_focus_requested = false;
};

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ENTITY_RENAME_HPP