#ifndef OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP

#include <omega/texture/texture_handle.hpp>
#include <omega_editor/layout/panel_content.hpp>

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
    TextureAssetsPanel(const omega::TextureSystem& textures, const omega::GpuTextureSystem& gpu_textures);

    const char* title() const override;
    void render() override;

    void set_thumbnail_cache(TextureThumbnailCache& thumbnails);

  private:
    enum class ViewMode
    {
        List,
        Grid
    };

    const omega::TextureSystem& m_textures;
    const omega::GpuTextureSystem& m_gpu_textures;

    TextureThumbnailCache* m_thumbnails = nullptr;

    ViewMode m_view_mode = ViewMode::Grid;

    omega::TextureHandle m_selected_texture;

    static constexpr int min_columns = 4;
    static constexpr int max_columns = 16;

    int m_grid_columns = 12;

    bool m_resident_only = false;

    int m_preview_layer = 0;

    void render_overview();
    void render_toolbar();

    void render_list();
    void render_grid();

    bool is_visible(omega::TextureHandle handle) const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP