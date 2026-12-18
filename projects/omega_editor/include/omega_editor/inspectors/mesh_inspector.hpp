#ifndef OMEGA_EDITOR_MESH_INSPECTOR_HPP
#define OMEGA_EDITOR_MESH_INSPECTOR_HPP

#include <omega_graphics/mesh/mesh_handle.hpp>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;

class MeshInspector
{
  public:
    MeshInspector(omega::GraphicsAssetSystem& assets);

    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    void render(omega::MeshHandle handle);

  private:
    omega::GraphicsAssetSystem& m_assets;

    RenderedThumbnailCache* m_thumbnails = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MESH_INSPECTOR_HPP
