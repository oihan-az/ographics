#ifndef OMEGA_EDITOR_PREFAB_INSPECTOR_HPP
#define OMEGA_EDITOR_PREFAB_INSPECTOR_HPP

#include <omega_scene/prefab/prefab_handle.hpp>

namespace omega
{

class PrefabSystem;
class ComponentSerializationRegistry;

} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;

class PrefabInspector
{
  public:
    PrefabInspector(const omega::PrefabSystem& prefabs, const omega::ComponentSerializationRegistry& serializers);

    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    void render(omega::PrefabHandle handle);

  private:
    const omega::PrefabSystem& m_prefabs;
    const omega::ComponentSerializationRegistry& m_serializers;

    RenderedThumbnailCache* m_thumbnails = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREFAB_INSPECTOR_HPP
