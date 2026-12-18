#include <omega_editor/editor.hpp>
#include <omega_editor/selection/asset_selection_navigation.hpp>

#include <omega_editor/selection/handlers/mesh_selection_handler.hpp>
#include <omega_editor/selection/handlers/texture_selection_handler.hpp>
#include <omega_editor/selection/handlers/model_selection_handler.hpp>
#include <omega_editor/selection/handlers/prefab_selection_handler.hpp>
#include <omega_editor/selection/handlers/material_selection_handler.hpp>

namespace omega_editor
{

void Editor::register_asset_selection_handlers()
{
    const AssetSelectionNavigation navigation{m_assets_panel, m_properties_panel, m_inspector_content};
    const auto& assets = m_engine.graphics().assets();

    register_mesh_selection_handler(m_asset_selection, assets, m_mesh_inspector, m_mesh_assets_content, navigation);
    register_texture_selection_handler(m_asset_selection, assets, m_texture_inspector, m_texture_assets_content,
                                       navigation);
    register_model_selection_handler(m_asset_selection, m_models, m_model_inspector, m_model_assets_content,
                                     navigation);
    register_prefab_selection_handler(m_asset_selection, m_engine.prefabs(), m_prefab_inspector,
                                      m_prefab_assets_content, navigation);
    register_material_selection_handler(m_asset_selection, assets, m_material_editors, m_material_inspector,
                                        m_material_assets_content, navigation);
}

} // namespace omega_editor
