#ifndef OMEGA_EDITOR_MATERIAL_THUMBNAIL_CACHE_TPP
#define OMEGA_EDITOR_MATERIAL_THUMBNAIL_CACHE_TPP

#include <omega/material/material_system.hpp>

#include <utility>

namespace omega_editor
{

template <typename T>
void MaterialThumbnailCache::register_material(std::function<void(PreviewPipeline&, omega::MaterialHandle<T>)> select)
{
    using Handle = omega::MaterialHandle<T>;

    const std::type_index type = typeid(Handle);

    if (m_handlers.contains(type) || !select)
        return;

    MaterialPreviewHandler handler{};

    handler.has = [](const Key& key, const omega::MaterialSystem& materials)
    {
        if (key.type != typeid(Handle))
            return false;

        return materials.has(Handle{key.index, key.generation});
    };

    handler.select = [select = std::move(select)](PreviewPipeline& pipeline, const Key* key)
    {
        Handle handle{};

        if (key)
            handle = Handle{key->index, key->generation};

        select(pipeline, handle);
    };

    m_handlers.emplace(type, std::move(handler));
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_THUMBNAIL_CACHE_TPP