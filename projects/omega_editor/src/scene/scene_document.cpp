#include <omega_editor/scene/scene_document.hpp>

#include <omega/core/entity/entity_system.hpp>

#include <exception>
#include <utility>
#include <vector>

namespace omega_editor
{

SceneDocument::SceneDocument(omega::EntitySystem& entities, omega::ComponentSystem& components,
                             omega::HierarchySystem& hierarchy,
                             const omega::ComponentSerializationRegistry& serializers)
    : m_entities(entities), m_components(components), m_hierarchy(hierarchy), m_serializers(serializers)
{
}

void SceneDocument::exclude(omega::Entity entity)
{
    m_excluded.insert(entity);
    m_scene.untrack(entity);
}

void SceneDocument::synchronize()
{
    std::vector<omega::Entity> stale;
    for (const auto& [entity, _] : m_scene.entities())
    {
        if (!m_entities.is_alive(entity) || m_excluded.contains(entity))
            stale.push_back(entity);
    }

    for (const auto entity : stale)
        m_scene.untrack(entity);

    for (const auto entity : m_entities)
    {
        if (!m_excluded.contains(entity))
            m_scene.track(entity);
    }
}

const std::optional<std::filesystem::path>& SceneDocument::path() const
{
    return m_path;
}

const omega::Scene& SceneDocument::scene() const
{
    return m_scene;
}

omega::SceneDesc SceneDocument::capture(const omega::ComponentSerializationContext& context)
{
    synchronize();
    return omega::SceneSerializer::capture(m_scene, m_entities, m_components, m_hierarchy, m_serializers, context);
}

bool SceneDocument::has_changes(const omega::ComponentSerializationContext& context)
{
    m_dirty = true;
    if (m_saved)
        m_dirty = capture(context) != *m_saved;

    return m_dirty;
}

void SceneDocument::refresh_dirty_state(const omega::ComponentSerializationContext& context)
{
    const auto now = std::chrono::steady_clock::now();
    if (now < m_next_dirty_check)
        return;

    try
    {
        has_changes(context);
    }
    catch (const std::exception&)
    {
        // Unserializable scene data must not appear saved
        m_dirty = true;
    }

    m_next_dirty_check = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
}

bool SceneDocument::is_dirty() const
{
    return m_dirty;
}

void SceneDocument::replace(const omega::SceneDesc& desc, const omega::ComponentSerializationContext& context)
{
    synchronize();

    auto replacement =
        omega::SceneSerializer::instantiate(desc, m_entities, m_components, m_hierarchy, m_serializers, context);

    for (const auto& [entity, _] : m_scene.entities())
        m_entities.destroy_entity(entity);

    m_scene = std::move(replacement);
    m_path.reset();
    m_saved.reset();
    m_dirty = true;
    m_next_dirty_check = {};
}

void SceneDocument::mark_saved(std::filesystem::path path, omega::SceneDesc saved)
{
    m_path = std::move(path);
    m_saved = std::move(saved);
    m_dirty = false;
    m_next_dirty_check = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
}

} // namespace omega_editor
