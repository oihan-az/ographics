#ifndef OMEGA_EDITOR_TEXTURE_INSPECTION_PANEL_HPP
#define OMEGA_EDITOR_TEXTURE_INSPECTION_PANEL_HPP

#include <omega/texture/texture_handle.hpp>
#include <omega_editor/layout/panel_content.hpp>

namespace omega
{

class TextureSystem;
class GpuTextureSystem;

} // namespace omega

namespace omega_editor
{

class TextureAssetsPanel;

class TextureInspectionPanel : public PanelContent
{
  public:
    TextureInspectionPanel(const omega::TextureSystem& textures, const omega::GpuTextureSystem& gpu_textures,
                           TextureAssetsPanel& assets);

    const char* title() const override;

    void render() override;

  private:
    const omega::TextureSystem& m_textures;
    const omega::GpuTextureSystem& m_gpu_textures;

    TextureAssetsPanel& m_assets;

    omega::TextureHandle m_last_selected;

    int m_preview_layer = 0;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_INSPECTION_PANEL_HPP