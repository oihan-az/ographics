#include <omega_editor/editor.hpp>

#include <omega_editor/inspectors/entity_inspector.hpp>
#include <omega_editor/inspectors/editor_camera_inspector.hpp>
#include <omega_editor/inspectors/asset_inspector.hpp>

namespace omega_editor
{

void Editor::register_inspectors()
{
    register_entity_inspector(m_inspectors, m_entity_inspector);
    register_editor_camera_inspector(m_inspectors, m_camera_entity, m_camera_inspector, m_in_prefab_mode);
    register_asset_inspector(m_inspectors, m_asset_selection);
}

} // namespace omega_editor
