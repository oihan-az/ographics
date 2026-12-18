#ifndef OMEGA_EDITOR_TEXTURE_INSPECTOR_HPP
#define OMEGA_EDITOR_TEXTURE_INSPECTOR_HPP

#include <omega_graphics/texture/texture_handle.hpp>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class TextureThumbnailCache;

class TextureInspector
{
  public:
    TextureInspector(omega::GraphicsAssetSystem& assets);

    void render(omega::TextureHandle handle);

    void set_thumbnail_cache(TextureThumbnailCache& cache);

  private:
    omega::GraphicsAssetSystem& m_assets;

    TextureThumbnailCache* m_thumbnails = nullptr;

    omega::TextureHandle m_last_selected;

    int m_preview_layer = 0;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_INSPECTOR_HPP
