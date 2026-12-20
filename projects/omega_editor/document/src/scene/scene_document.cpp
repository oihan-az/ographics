#include <omega_editor/scene/scene_document.hpp>

#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_scene/transform/transform_system.hpp>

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

bool SceneDocument::rename(omega::Entity entity, const std::string& name)
{
    if (!m_entities.is_alive(entity) || m_excluded.contains(entity))
        return false;

    const auto* previous = omega::get_entity_name(entity, m_components);
    return apply(
        [this, entity, before = previous ? previous->value : std::string{}, after = name](bool forward)
        {
            if (!m_entities.is_alive(entity))
                return false;

            const auto* current = omega::get_entity_name(entity, m_components);
            const auto& expected = forward ? before : after;
            if (current ? current->value != expected : !expected.empty())
                return false;

            return omega::set_entity_name(entity, m_components, forward ? after : before);
        });
}

bool SceneDocument::reparent(omega::TransformSystem& transforms, omega::Entity entity,
                             std::optional<omega::Entity> parent)
{
    if (!m_entities.is_alive(entity) || m_excluded.contains(entity))
        return false;

    const auto previous = m_hierarchy.get_parent(entity);
    const auto next = parent.value_or(omega::Entity::invalid());
    if (previous == next)
        return false;

    return apply(
        [this, &transforms, entity, previous, next](bool forward)
        {
            const auto target = forward ? next : previous;
            if (!m_entities.is_alive(entity) || m_hierarchy.get_parent(entity) != (forward ? previous : next))
                return false;

            if (target == omega::Entity::invalid())
                return transforms.clear_parent_keep_world(entity);

            return m_entities.is_alive(target) && transforms.set_parent_keep_world(entity, target);
        });
}

bool SceneDocument::apply(Edit edit)
{
    if (m_edit_cursor == m_edits.capacity())
        m_edits.reserve(m_edit_cursor * 2 + 1);
    if (!edit(true))
        return false;

    m_edits.resize(m_edit_cursor);
    m_edits.push_back(std::move(edit));
    ++m_edit_cursor;
    invalidate_dirty_state();
    return true;
}

void SceneDocument::undo()
{
    while (m_edit_cursor > 0)
    {
        if (m_edits[--m_edit_cursor](false))
        {
            invalidate_dirty_state();
            return;
        }
    }
}

void SceneDocument::redo()
{
    while (m_edit_cursor < m_edits.size())
    {
        if (m_edits[m_edit_cursor++](true))
        {
            invalidate_dirty_state();
            return;
        }
    }
}

void SceneDocument::invalidate_dirty_state()
{
    m_dirty = true;
    m_next_dirty_check = {};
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
    m_edits.clear();
    m_edit_cursor = 0;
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
