#include <omega_editor/editor.hpp>

#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/model/model_system.hpp>

#include <string>
#include <string_view>

namespace omega_editor
{

void Editor::register_asset_selection_handlers()
{
    // This is the composition root. The registry, InspectorPanel and
    // EditorSelection themselves have no concrete asset dependencies
    const auto focus = [this](auto& panel, auto handle)
    {
        if (!panel.select(handle))
            return false;

        m_assets_panel.select_content(panel);
        m_properties_panel.select_content(m_inspector_content);
        return true;
    };

    const auto graphics_name = [this](omega::AssetId id, std::string_view kind)
    {
        const auto* info = m_engine.graphics().assets().inspect(id);
        if (info && !info->options.name.empty())
            return info->options.name;

        return std::string(kind) + " " + std::to_string(id.index);
    };

    m_asset_selection.register_handler<omega::MeshHandle>(
        {.is_valid = [this](omega::MeshHandle handle)
         { return m_engine.graphics().assets().inspect(handle) != nullptr; },
         .display_name = [graphics_name](omega::MeshHandle handle)
         { return graphics_name(omega::AssetId::from(handle), "Mesh"); },
         .inspect = [this](omega::MeshHandle handle) { m_mesh_inspector.render(handle); },
         .navigate =
             [this, focus](omega::MeshHandle handle)
         {
             return focus(m_mesh_assets_content, handle);
         }});

    m_asset_selection.register_handler<omega::TextureHandle>(
        {.is_valid = [this](omega::TextureHandle handle)
         { return m_engine.graphics().assets().inspect(handle) != nullptr; },
         .display_name = [graphics_name](omega::TextureHandle handle)
         { return graphics_name(omega::AssetId::from(handle), "Texture"); },
         .inspect = [this](omega::TextureHandle handle) { m_texture_inspector.render(handle); },
         .navigate =
             [this, focus](omega::TextureHandle handle)
         {
             return focus(m_texture_assets_content, handle);
         }});

    m_asset_selection.register_handler<omega::ModelHandle>(
        {.is_valid = [this](omega::ModelHandle handle) { return m_models.is_valid(handle); },
         .display_name =
             [this](omega::ModelHandle handle)
         {
             const auto* model = m_models.get(handle);
             return model && !model->name.empty() ? model->name : "Model " + std::to_string(handle.index);
         },
         .inspect = [this](omega::ModelHandle handle) { m_model_inspector.render(handle); },
         .navigate =
             [this, focus](omega::ModelHandle handle)
         {
             return focus(m_model_assets_content, handle);
         }});

    // Each registered material editor describes its own concrete handle type
    // The selection infrastructure does not need to know those types
    for (const auto& editor : m_material_editors.editors())
        m_asset_selection.register_handler(
            editor.type, {.is_valid =
                              [this](omega::AssetId id)
                          {
                              const auto* material_editor = m_material_editors.find(id);
                              return material_editor && material_editor->has(id, m_engine.graphics().assets());
                          },
                          .display_name = [graphics_name](omega::AssetId id) { return graphics_name(id, "Material"); },
                          .inspect = [this](omega::AssetId id) { m_material_inspector.render(id); },
                          .navigate =
                              [this, focus](omega::AssetId id)
                          {
                              return focus(m_material_assets_content, id);
                          }});
}

} // namespace omega_editor
