#ifndef OMEGA_EDITOR_MATERIAL_INSPECTOR_HPP
#define OMEGA_EDITOR_MATERIAL_INSPECTOR_HPP

#include <omega_editor/material_editor/material_editor_context.hpp>
#include <omega_editor/widgets/asset_browser.hpp>

#include <optional>

namespace omega
{
class GraphicsAssetSystem;
} // namespace omega

namespace omega_editor
{

class SceneDocument;

class MaterialInspector
{
  public:
    MaterialInspector(omega::GraphicsAssetSystem& materials, SceneDocument& document);

    void render(widgets::AssetBrowserKey selected);

    void set_context(MaterialEditorContext context);

  private:
    omega::GraphicsAssetSystem& m_materials;
    SceneDocument& m_document;
    std::optional<MaterialEditorContext> m_context;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_INSPECTOR_HPP
