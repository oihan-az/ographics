#ifndef OMEGA_EDITOR_TEXTURE_INSPECTOR_HPP
#define OMEGA_EDITOR_TEXTURE_INSPECTOR_HPP

#include <omega/texture/texture_handle.hpp>

namespace omega
{

class TextureSystem;
class GpuTextureSystem;

} // namespace omega

namespace omega_editor
{

class TextureThumbnailCache;

class TextureInspector
{
  public:
    TextureInspector(const omega::TextureSystem& textures, const omega::GpuTextureSystem& gpu_textures);

    void render(omega::TextureHandle handle);

    void set_thumbnail_cache(TextureThumbnailCache& cache);

  private:
    const omega::TextureSystem& m_textures;
    const omega::GpuTextureSystem& m_gpu_textures;

    TextureThumbnailCache* m_thumbnails = nullptr;

    omega::TextureHandle m_last_selected;

    int m_preview_layer = 0;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_INSPECTOR_HPP