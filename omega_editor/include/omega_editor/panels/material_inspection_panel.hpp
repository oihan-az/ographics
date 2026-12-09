#ifndef OMEGA_EDITOR_MATERIAL_INSPECTION_PANEL_HPP
#define OMEGA_EDITOR_MATERIAL_INSPECTION_PANEL_HPP

#include <omega_editor/layout/panel_content.hpp>
#include <omega/texture/texture_handle.hpp>

#include <optional>
#include <functional>

namespace omega
{
class MaterialSystem;
class TextureSystem;
} // namespace omega

namespace omega_editor
{

class MaterialAssetsPanel;
class MaterialEditorRegistry;

class MaterialInspectionPanel : public PanelContent
{
  public:
    MaterialInspectionPanel(omega::MaterialSystem& materials, omega::TextureSystem& textures,
                            const MaterialEditorRegistry& editors,
                            MaterialAssetsPanel& assets);

    const char* title() const override;

    void render() override;

    void set_texture_callbacks(std::function<std::optional<ImTextureID>(omega::TextureHandle)> thumbnail,
                               std::function<void(omega::TextureHandle)> select);

  private:
    omega::MaterialSystem& m_materials;
    const omega::TextureSystem& m_textures;

    std::function<std::optional<ImTextureID>(omega::TextureHandle)> m_texture_thumbnail;
    std::function<void(omega::TextureHandle)> m_select_texture;

    const MaterialEditorRegistry& m_editors;
    MaterialAssetsPanel& m_assets;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_INSPECTION_PANEL_HPP