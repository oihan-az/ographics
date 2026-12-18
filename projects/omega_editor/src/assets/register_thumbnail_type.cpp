#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_graphics/graphics_system.hpp>

#include <utility>

namespace omega_editor
{

void RenderedThumbnailCache::register_type(std::type_index type, Build build, Validate validate, Revision revision)
{
    if (!build)
        return;

    if (!validate)
    {
        validate = [this](const Key& key)
        {
            return m_graphics.assets().inspect(key) != nullptr;
        };
    }

    if (!revision)
    {
        revision = [this](const Key& key)
        {
            return m_graphics.assets().dependency_revision(key);
        };
    }

    m_handlers.insert_or_assign(type, Handler{std::move(build), std::move(validate), std::move(revision)});
}

} // namespace omega_editor
