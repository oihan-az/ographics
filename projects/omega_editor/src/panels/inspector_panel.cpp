#include <omega_editor/panels/inspector_panel.hpp>

#include <omega_editor/inspectors/entity_inspector.hpp>
#include <omega_editor/inspectors/editor_camera_inspector.hpp>

#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

#include <algorithm>

namespace omega_editor
{

InspectorPanel::InspectorPanel(const EditorSelection& selection, const omega::Entity& camera_entity,
                               EntityInspector& entity_inspector, EditorCameraInspector& camera_inspector,
                               const AssetSelectionRegistry& assets)
    : m_selection(selection),
      m_camera_entity(camera_entity),
      m_entity_inspector(entity_inspector),
      m_camera_inspector(camera_inspector),
      m_assets(assets)
{
}

const char* InspectorPanel::title() const
{
    return "Inspector";
}

void InspectorPanel::render()
{
    // Snapshot the selection because inspection can
    // trigger navigation to another object
    const Selection selection = m_selection.get();

    const auto* entity = std::get_if<omega::Entity>(&selection);

    const std::optional<omega::Entity> current_entity = entity ? std::optional<omega::Entity>{*entity} : std::nullopt;

    // Reset temporary scene entity inspection state
    ImGui::PushID("EntityInspector");

    if (current_entity != m_last_entity)
    {
        m_entity_inspector.reset();
        m_last_entity = current_entity;
    }

    // Regular scene entity
    if (entity && *entity != m_camera_entity)
    {
        m_entity_inspector.render(*entity);

        ImGui::PopID();
        return;
    }

    ImGui::PopID();

    // Internal editor camera
    if (entity && *entity == m_camera_entity)
    {
        ImGui::PushID("EditorCameraInspector");

        m_camera_inspector.render(*entity);

        ImGui::PopID();
        return;
    }

    if (const auto* asset = std::get_if<omega::AssetId>(&selection))
    {
        ImGui::PushID("AssetInspector");
        ImGui::PushID(asset->type.name());
        ImGui::PushID(static_cast<int>(asset->index));
        ImGui::PushID(static_cast<int>(asset->generation));

        const bool inspected = m_assets.inspect(*asset);

        ImGui::PopID();
        ImGui::PopID();
        ImGui::PopID();
        ImGui::PopID();

        if (inspected)
            return;
    }

    render_empty_state();
}

void InspectorPanel::render_empty_state() const
{
    const fonts::ScopedFont font(fonts::medium());

    const char* message = "No object selected";

    const ImVec2 available = ImGui::GetContentRegionAvail();
    const ImVec2 text_size = ImGui::CalcTextSize(message);
    const ImVec2 cursor = ImGui::GetCursorPos();

    ImGui::SetCursorPos(ImVec2(cursor.x + std::max(0.0f, (available.x - text_size.x) * 0.5f),
                               cursor.y + std::max(0.0f, (available.y - text_size.y) * 0.5f)));

    ImGui::TextDisabled("%s", message);
}

} // namespace omega_editor
