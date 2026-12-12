#ifndef OMEGA_EDITOR_MESH_INSPECTOR_HPP
#define OMEGA_EDITOR_MESH_INSPECTOR_HPP

#include <omega/mesh/mesh_handle.hpp>

namespace omega
{

class MeshSystem;
class GpuMeshSystem;

} // namespace omega

namespace omega_editor
{

class MeshThumbnailCache;

class MeshInspector
{
  public:
    MeshInspector(const omega::MeshSystem& meshes, const omega::GpuMeshSystem& gpu_meshes);

    void set_thumbnail_cache(MeshThumbnailCache& cache);

    void render(omega::MeshHandle handle);

  private:
    const omega::MeshSystem& m_meshes;
    const omega::GpuMeshSystem& m_gpu_meshes;

    MeshThumbnailCache* m_thumbnails = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MESH_INSPECTOR_HPP