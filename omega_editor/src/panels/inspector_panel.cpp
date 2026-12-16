#include <omega_editor/panels/inspector_panel.hpp>

#include <omega_editor/inspectors/entity_inspector.hpp>
#include <omega_editor/inspectors/mesh_inspector.hpp>
#include <omega_editor/inspectors/material_inspector.hpp>
#include <omega_editor/inspectors/texture_inspector.hpp>
#include <omega_editor/inspectors/editor_camera_inspector.hpp>
#include <omega_editor/inspectors/model_inspector.hpp>

#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

#include <algorithm>

namespace omega_editor
{

InspectorPanel::InspectorPanel(const EditorSelection& selection, const omega::Entity& camera_entity,
                               EntityInspector& entity_inspector, EditorCameraInspector& camera_inspector,
                               MeshInspector& mesh_inspector, TextureInspector& texture_inspector,
                               MaterialInspector& material_inspector, ModelInspector& model_inspector)
    : m_selection(selection),
      m_camera_entity(camera_entity),
      m_entity_inspector(entity_inspector),
      m_camera_inspector(camera_inspector),
      m_mesh_inspector(mesh_inspector),
      m_texture_inspector(texture_inspector),
      m_material_inspector(material_inspector),
      m_model_inspector(model_inspector)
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

    // Mesh
    if (const auto* mesh = std::get_if<omega::MeshHandle>(&selection))
    {
        ImGui::PushID("MeshInspector");

        m_mesh_inspector.render(*mesh);

        ImGui::PopID();

        return;
    }

    // Texture
    if (const auto* texture = std::get_if<omega::TextureHandle>(&selection))
    {
        ImGui::PushID("TextureInspector");

        m_texture_inspector.render(*texture);

        ImGui::PopID();
        return;
    }

    // Material
    if (const auto* material = std::get_if<MaterialSelection>(&selection))
    {
        ImGui::PushID("MaterialInspector");

        m_material_inspector.render(material->key);

        ImGui::PopID();
        return;
    }

    // Model
    if (const auto* model = std::get_if<omega::ModelHandle>(&selection))
    {
        ImGui::PushID("ModelInspector");

        m_model_inspector.render(*model);

        ImGui::PopID();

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
