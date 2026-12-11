#ifndef OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP

#include <omega/texture/texture_handle.hpp>

#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/widgets/asset_browser.hpp>

namespace omega
{

class TextureSystem;
class GpuTextureSystem;

} // namespace omega

namespace omega_editor
{

class TextureThumbnailCache;

class TextureAssetsPanel : public PanelContent
{
  public:
    TextureAssetsPanel(const omega::TextureSystem& textures, const omega::GpuTextureSystem& gpu_textures,
                       EditorSelection& selection);

    const char* title() const override;

    void render() override;

    void set_thumbnail_cache(TextureThumbnailCache& thumbnails);

    bool select(omega::TextureHandle handle);

    std::optional<ImTextureID> get_thumbnail(omega::TextureHandle handle, uint32_t array_layer = 0);

  private:
    const omega::TextureSystem& m_textures;
    const omega::GpuTextureSystem& m_gpu_textures;

    EditorSelection& m_selection;

    widgets::AssetBrowser m_browser;

    std::vector<widgets::AssetBrowserItem> collect_assets() const;

    TextureThumbnailCache* m_thumbnails = nullptr;

    bool m_resident_only = false;

    omega::TextureHandle m_last_selected;
    int m_preview_layer = 0;

    void render_overview();
    void render_toolbar(omega::TextureHandle selected);

    bool is_visible(omega::TextureHandle handle) const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP