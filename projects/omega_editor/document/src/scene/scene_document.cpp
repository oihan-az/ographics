#include <omega_editor/scene/scene_document.hpp>

#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_scene/prefab/prefab_connection.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>

#include <algorithm>
#include <exception>
#include <memory>
#include <utility>
#include <string_view>
#include <vector>

namespace omega_editor
{

namespace
{

bool same_transform(const omega::Transform& a, const omega::Transform& b)
{
    return a.position == b.position && a.rotation == b.rotation && a.scale == b.scale;
}

struct EntityChange
{
    std::optional<omega::SceneEntityDesc> before;
    std::optional<omega::SceneEntityDesc> after;
};

std::vector<EntityChange> entity_changes(const omega::SceneDesc& before, const omega::SceneDesc& after)
{
    using Record = const omega::SceneEntityDesc*;
    std::unordered_map<std::string_view, Record> previous;
    std::unordered_map<std::string_view, Record> next;
    for (const auto& entity : before.entities)
        previous.emplace(entity.id, &entity);
    for (const auto& entity : after.entities)
        next.emplace(entity.id, &entity);

    std::vector<EntityChange> result;
    for (const auto& entity : before.entities)
    {
        const auto found = next.find(entity.id);
        if (found == next.end())
            result.push_back({entity, std::nullopt});
        else if (entity != *found->second)
            result.push_back({entity, *found->second});
    }
    for (const auto& entity : after.entities)
    {
        if (!previous.contains(entity.id))
            result.push_back({std::nullopt, entity});
    }

    return result;
}

const omega::SerializedComponent* find_component(const omega::SerializedComponents& components, const std::string& name)
{
    const auto found = components.find(name);
    return found == components.end() ? nullptr : &found->second;
}

bool same_component(const omega::SerializedComponent* left, const omega::SerializedComponent* right)
{
    return left && right ? *left == *right : left == right;
}

std::optional<omega::SceneDesc> apply_entity_changes(const omega::SceneDesc& current,
                                                     const std::vector<EntityChange>& changes, bool forward)
{
    auto desired = current;
    std::unordered_map<std::string, std::size_t> indices;
    for (std::size_t i = 0; i < desired.entities.size(); ++i)
        indices.emplace(desired.entities[i].id, i);

    std::unordered_set<std::string> removed;
    for (const auto& change : changes)
    {
        const auto& expected = forward ? change.before : change.after;
        const auto& replacement = forward ? change.after : change.before;
        const auto& id = expected ? expected->id : replacement->id;
        const auto found = indices.find(id);

        if (!expected)
        {
            if (found != indices.end())
                return std::nullopt;

            desired.entities.push_back(*replacement);
            continue;
        }

        if (found == indices.end())
            return std::nullopt;

        auto& entity = desired.entities[found->second];
        if (!replacement)
        {
            if (entity != *expected)
                return std::nullopt;

            removed.insert(id);
            continue;
        }

        if (expected->parent != replacement->parent)
        {
            if (entity.parent != expected->parent)
                return std::nullopt;
            entity.parent = replacement->parent;
        }

        for (const auto& [name, before] : expected->components)
        {
            const auto* after = find_component(replacement->components, name);
            if (after && *after == before)
                continue;
            if (!same_component(find_component(entity.components, name), &before))
                return std::nullopt;

            if (after)
                entity.components.insert_or_assign(name, *after);
            else
                entity.components.erase(name);
        }
        for (const auto& [name, after] : replacement->components)
        {
            if (expected->components.contains(name))
                continue;
            if (!entity.components.emplace(name, after).second)
                return std::nullopt;
        }
    }

    std::erase_if(desired.entities, [&](const auto& entity) { return removed.contains(entity.id); });
    return desired;
}

omega::ComponentSerializationContext history_asset_context()
{
    auto handles = std::make_shared<std::vector<omega::ErasedHandle>>();
    return {
        .write_asset =
            [handles](omega::ErasedHandle handle)
        {
            const auto found = std::find(handles->begin(), handles->end(), handle);
            const auto index = static_cast<std::size_t>(found - handles->begin());
            if (found == handles->end())
                handles->push_back(handle);
            return std::to_string(index);
        },
        .read_asset = [handles](const std::string& id) { return handles->at(std::stoull(id)); },
    };
}

} // namespace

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

    finish_transform();
    const auto* previous = omega::get_entity_name(entity, m_components);
    return apply({"Rename Entity",
                  [this, id = m_scene.track(entity), before = previous ? previous->value : std::string{},
                   after = name](bool forward)
                  {
                      const auto entity = find_entity(id);
                      if (!m_entities.is_alive(entity))
                          return false;

                      const auto* current = omega::get_entity_name(entity, m_components);
                      const auto& expected = forward ? before : after;
                      if (current ? current->value != expected : !expected.empty())
                          return false;

                      return omega::set_entity_name(entity, m_components, forward ? after : before);
                  },
                  HistoryIcon::Rename});
}

bool SceneDocument::reparent(omega::TransformSystem& transforms, omega::Entity entity,
                             std::optional<omega::Entity> parent)
{
    if (!m_entities.is_alive(entity) || m_excluded.contains(entity) ||
        (parent && (!m_entities.is_alive(*parent) || m_excluded.contains(*parent))))
        return false;

    const auto previous_parent = m_hierarchy.get_parent(entity);
    if (previous_parent == parent.value_or(omega::Entity{}) ||
        (previous_parent.is_valid() && m_excluded.contains(previous_parent)) || !begin_scene_action())
        return false;

    struct Placement
    {
        std::optional<std::string> parent;
        std::optional<omega::Transform> local;
    };
    const auto placement = [this](omega::Entity child)
    {
        Placement result;
        const auto parent = m_hierarchy.get_parent(child);
        if (parent.is_valid())
            result.parent = m_scene.track(parent);
        if (const auto* transform = editable_transform(child))
            result.local = *transform;
        return result;
    };
    auto before = placement(entity);
    const auto id = m_scene.track(entity);
    if (!(parent ? transforms.set_parent_keep_world(entity, *parent) : transforms.clear_parent_keep_world(entity)))
        return false;

    m_pending_scene_action = [this, entity, id, label = parent ? "Reparent Entity" : "Move Entity to Root",
                              before = std::move(before), placement]
    {
        const auto after = placement(entity);
        if (before.parent == after.parent)
            return;

        apply({label,
               [this, id, before, after](bool forward)
               {
                   const auto child = find_entity(id);
                   const auto& expected = forward ? before : after;
                   const auto& target = forward ? after : before;
                   const auto previous = expected.parent ? find_entity(*expected.parent) : omega::Entity{};
                   const auto parent = target.parent ? find_entity(*target.parent) : omega::Entity{};
                   if (!child.is_valid() || (expected.parent && !previous.is_valid()) ||
                       (target.parent && !parent.is_valid()) || m_hierarchy.get_parent(child) != previous)
                       return false;

                   auto* local = editable_transform(child);
                   if (static_cast<bool>(local) != expected.local.has_value() ||
                       (local && (!target.local || !same_transform(*local, *expected.local))))
                       return false;

                   const auto result =
                       parent.is_valid() ? m_hierarchy.set_parent(child, parent) : m_hierarchy.clear_parent(child);
                   if (!result)
                       return false;

                   if (local)
                       write_transform(child, *local, *target.local);
                   m_history_restore_pending = true;
                   return true;
               },
               HistoryIcon::Reparent},
              true);
    };
    return true;
}

omega::Transform* SceneDocument::editable_transform(omega::Entity entity)
{
    if (!m_entities.is_alive(entity) || m_excluded.contains(entity) ||
        !m_components.has_requested<omega::Transform>(entity))
        return nullptr;

    return m_components.get<omega::Transform>(entity);
}

void SceneDocument::write_transform(omega::Entity entity, omega::Transform& transform, const omega::Transform& value)
{
    transform = value;
    m_components.mark_dirty<omega::Transform>(entity);
}

void SceneDocument::preview_transform(omega::Entity entity, const omega::Transform& value, TransformSource source,
                                      bool active)
{
    if (m_pending_scene_action || m_history_restore_pending)
        return;

    if (m_cancelled_transform_source == source)
    {
        if (!active)
            m_cancelled_transform_source.reset();
        return;
    }

    auto* transform = editable_transform(entity);
    if (!transform)
        return;

    const bool owns_edit = m_transform_edit && m_transform_edit->entity == entity && m_transform_edit->source == source;
    if (!same_transform(*transform, value))
    {
        if (!owns_edit)
        {
            finish_transform();
            m_transform_edit = TransformEdit{entity, *transform, value, source};
        }
        m_transform_edit->after = value;
        write_transform(entity, *transform, value);
    }
    else if (!owns_edit)
        return;

    m_transform_edit->active_this_frame = active;
    if (!active)
        finish_transform();
}

bool SceneDocument::is_transform_editing() const
{
    return m_transform_edit.has_value();
}

bool SceneDocument::cancel_transform()
{
    if (!m_transform_edit)
        return false;

    const auto& edit = *m_transform_edit;
    if (auto* transform = editable_transform(edit.entity); transform && same_transform(*transform, edit.after))
        write_transform(edit.entity, *transform, edit.before);

    m_cancelled_transform_source = edit.source;
    m_transform_edit.reset();
    return true;
}

void SceneDocument::end_transform_frame()
{
    if (m_transform_edit && !std::exchange(m_transform_edit->active_this_frame, false))
        finish_transform();
}

void SceneDocument::finish_transform()
{
    if (!m_transform_edit)
        return;

    const auto edit = *m_transform_edit;
    const auto* transform = editable_transform(edit.entity);
    if (transform && same_transform(*transform, edit.after) && !same_transform(edit.before, edit.after))
    {
        apply({"Edit Transform",
               [this, edit, id = m_scene.track(edit.entity)](bool forward)
               {
                   const auto entity = find_entity(id);
                   auto* target = editable_transform(entity);
                   if (!target || !same_transform(*target, forward ? edit.before : edit.after))
                       return false;

                   write_transform(entity, *target, forward ? edit.after : edit.before);
                   return true;
               },
               HistoryIcon::Transform},
              true);
    }
    m_transform_edit.reset();
}

bool SceneDocument::apply(Edit edit, bool already_applied)
{
    if (edit.scope != HistoryScope::Asset && (m_pending_scene_action || m_history_restore_pending))
        return false;

    if (m_edit_cursor == m_edits.capacity())
        m_edits.reserve(m_edit_cursor * 2 + 1);
    if (!already_applied && !edit.replay(true))
        return false;

    if (edit.scope == HistoryScope::Pipeline)
        ++m_pipeline_configuration_revision;

    m_edits.resize(m_edit_cursor);
    edit.revision = m_next_revision++;
    if (edit.gesture != 0 && edit.gesture == m_merge_gesture && !m_edits.empty())
    {
        auto& previous = m_edits.back();
        if (previous.gesture == edit.gesture && previous.label == edit.label && previous.scope == edit.scope &&
            previous.item_type == edit.item_type)
        {
            if (!previous.initial_replay)
                previous.initial_replay = std::move(previous.replay);
            previous.replay = std::move(edit.replay);
            previous.revision = edit.revision;
            m_history_error.clear();
            return true;
        }
    }

    m_merge_gesture = edit.gesture;
    m_edits.push_back(std::move(edit));
    m_history_error.clear();
    ++m_edit_cursor;
    return true;
}

void SceneDocument::end_history_frame(uint32_t active_control)
{
    if (active_control != m_merge_gesture)
        m_merge_gesture = 0;
}

void SceneDocument::forget_pipeline_history()
{
    forget_history_scope(HistoryScope::Pipeline);
}

void SceneDocument::forget_recording_history()
{
    forget_history_scope(HistoryScope::Recording);
}

void SceneDocument::forget_history_scope(HistoryScope scope)
{
    const auto matches = [scope](const Edit& edit)
    {
        return edit.scope == scope;
    };
    const auto applied_entries = std::count_if(m_edits.begin(), m_edits.begin() + m_edit_cursor, matches);
    m_edit_cursor -= static_cast<std::size_t>(applied_entries);
    std::erase_if(m_edits, matches);
    m_merge_gesture = 0;
}

bool SceneDocument::record_recording_edit(std::string label, std::function<bool(bool)> replay)
{
    finish_transform();
    Edit edit{std::move(label), std::move(replay), HistoryIcon::Camera};
    edit.scope = HistoryScope::Recording;
    return apply(std::move(edit));
}

bool SceneDocument::record_applied_edit(std::string label, std::function<bool(bool)> replay, HistoryIcon icon,
                                        HistoryScope scope, uint32_t gesture, std::type_index item_type)
{
    finish_transform();
    Edit edit{std::move(label), std::move(replay), icon};
    edit.scope = scope;
    edit.gesture = gesture;
    edit.item_type = item_type;
    return apply(std::move(edit), true);
}

bool SceneDocument::record_asset_lifecycle(std::string label, std::function<bool(bool)> replay, HistoryIcon icon,
                                           bool already_applied)
{
    finish_transform();
    Edit edit{std::move(label), std::move(replay), icon};
    edit.scope = HistoryScope::Asset;
    return apply(std::move(edit), already_applied);
}

void SceneDocument::request_history(bool forward)
{
    m_merge_gesture = 0;
    m_requested_history = forward;
}

void SceneDocument::replay_requested_history()
{
    const auto request = std::exchange(m_requested_history, std::nullopt);
    if (!request)
        return;

    if (*request)
        redo();
    else
        undo();
}

bool SceneDocument::undo()
{
    if (is_transform_editing() || m_pending_scene_action || m_history_restore_pending || m_edit_cursor == 0)
        return false;

    if (!replay_at(m_edit_cursor - 1, false))
        return false;

    --m_edit_cursor;
    return true;
}

bool SceneDocument::redo()
{
    if (is_transform_editing() || m_pending_scene_action || m_history_restore_pending ||
        m_edit_cursor == m_edits.size())
        return false;

    if (!replay_at(m_edit_cursor, true))
        return false;

    ++m_edit_cursor;
    return true;
}

bool SceneDocument::replay_at(std::size_t index, bool forward)
{
    m_history_error.clear();
    try
    {
        auto& edit = m_edits[index];
        const auto& replay = !forward && edit.initial_replay ? edit.initial_replay : edit.replay;
        if (replay(forward))
        {
            if (edit.scope == HistoryScope::Pipeline)
                ++m_pipeline_configuration_revision;
            return true;
        }
        m_history_error = "The scene no longer matches this action";
    }
    catch (const std::exception& error)
    {
        m_history_error = error.what();
    }
    return false;
}

const std::string& SceneDocument::history_error() const
{
    return m_history_error;
}

bool SceneDocument::record_entity_edit(std::string label, omega::Entity entity,
                                       std::function<bool(omega::Entity, bool)> replay, HistoryIcon icon,
                                       bool already_applied, uint32_t gesture, std::type_index item_type)
{
    if (!m_entities.is_alive(entity) || m_excluded.contains(entity))
        return false;

    finish_transform();
    Edit edit{std::move(label),
              [this, id = m_scene.track(entity), replay = std::move(replay)](bool forward)
              {
                  const auto target = find_entity(id);
                  return target.is_valid() && replay(target, forward);
              },
              icon};
    edit.gesture = gesture;
    edit.item_type = item_type;
    return apply(std::move(edit), already_applied);
}

std::type_index SceneDocument::history_item_type(std::size_t index) const
{
    return m_edits.at(index).item_type;
}

std::size_t SceneDocument::history_position() const
{
    return m_edit_cursor;
}
std::size_t SceneDocument::history_size() const
{
    return m_edits.size();
}
const std::string& SceneDocument::history_label(std::size_t index) const
{
    return m_edits.at(index).label;
}

omega::Entity SceneDocument::find_entity(const std::string& id) const
{
    for (const auto& [entity, identity] : m_scene.entities())
    {
        if (identity == id && m_entities.is_alive(entity))
            return entity;
    }
    return omega::Entity::invalid();
}

SceneDocument::HistoryIcon SceneDocument::history_icon(std::size_t index) const
{
    return m_edits.at(index).icon;
}

bool SceneDocument::begin_scene_action()
{
    if (m_pending_scene_action || m_history_restore_pending)
        return false;

    finish_transform();
    return true;
}

omega::Entity SceneDocument::create_entity()
{
    omega::Entity result;
    record_created_entities("Create Entity", HistoryIcon::Create,
                            [&]
                            {
                                result = m_entities.create_entity();
                                return std::vector{result};
                            });
    return result;
}

bool SceneDocument::record_created_entities(std::string label, HistoryIcon icon,
                                            const std::function<std::vector<omega::Entity>()>& create)
{
    if (!begin_scene_action())
        return false;

    const auto created = create();
    HistoryMembers members;
    for (const auto entity : created)
    {
        if (m_entities.is_valid(entity) && !m_entities.is_alive(entity) && !m_excluded.contains(entity))
            members.emplace(entity, m_scene.track(entity));
    }
    if (members.empty())
        return false;

    m_pending_scene_action = [this, label = std::move(label), icon, members = std::move(members)]() mutable
    {
        finish_scene_action(std::move(label), icon, {}, members, history_asset_context());
    };
    return true;
}

bool SceneDocument::delete_entity(omega::Entity entity, bool include_descendants)
{
    if (!m_entities.is_alive(entity) || m_excluded.contains(entity) || !begin_scene_action())
        return false;

    // Single deletion changes the parent and local transform of its surviving children
    std::vector<omega::Entity> affected{entity};
    for (std::size_t i = 0; i < affected.size(); ++i)
    {
        const auto& children = m_hierarchy.get_children(affected[i]);
        affected.insert(affected.end(), children.begin(), children.end());
        if (!include_descendants)
            break;
    }

    HistoryMembers members;
    for (const auto affected_entity : affected)
    {
        if (!m_entities.is_alive(affected_entity) || m_excluded.contains(affected_entity))
            return false;
        members.emplace(affected_entity, m_scene.track(affected_entity));
    }

    HistoryComponentFilter include_component;
    if (!include_descendants)
    {
        include_component = [deleted = members.at(entity)](const std::string& id, std::type_index type)
        {
            return id == deleted || type == typeid(omega::Transform);
        };
    }
    auto context = history_asset_context();
    auto before = capture_history(members, context, include_component);
    const bool queued =
        include_descendants ? m_entities.destroy_hierarchy(entity, m_hierarchy) : m_entities.destroy_entity(entity);
    if (!queued)
        return false;

    m_pending_scene_action = [this, include_descendants, before = std::move(before), members = std::move(members),
                              context = std::move(context), include_component = std::move(include_component)]() mutable
    {
        finish_scene_action(include_descendants ? "Delete Hierarchy" : "Delete Entity",
                            include_descendants ? HistoryIcon::DeleteHierarchy : HistoryIcon::Delete, std::move(before),
                            members, std::move(context), std::move(include_component));
    };
    return true;
}

bool SceneDocument::record_component_structure(std::string label, omega::Entity entity, std::type_index type,
                                               bool adding, const std::function<void()>& action)
{
    if (!m_entities.is_alive(entity) || m_excluded.contains(entity) || !begin_scene_action())
        return false;

    const auto& graph = m_components.dependency_graph();
    auto types = adding ? graph.dependency_order(type) : graph.removal_order(type, entity);
    if (adding)
    {
        std::erase_if(types,
                      [&](auto dependency)
                      {
                          const auto* node = graph.find(dependency);
                          return node->alternative || node->operations.has(entity);
                      });
        const auto serializers = m_serializers.registered_types();
        for (const auto added : types)
        {
            if (std::none_of(serializers.begin(), serializers.end(),
                             [&](const auto& serializer) { return serializer.second == added; }))
                throw std::invalid_argument(std::string("No serializer for component: ") + added.name());
        }
    }
    if (types.empty())
        return false;

    HistoryComponentFilter include_component = [types = std::move(types)](const std::string&, std::type_index type)
    {
        return std::find(types.begin(), types.end(), type) != types.end();
    };
    HistoryMembers members{{entity, m_scene.track(entity)}};
    auto context = history_asset_context();
    auto before = capture_history(members, context, include_component);
    action();

    m_pending_scene_action = [this, label = std::move(label), adding, before = std::move(before),
                              members = std::move(members), context = std::move(context),
                              include_component = std::move(include_component)]() mutable
    {
        finish_scene_action(std::move(label), adding ? HistoryIcon::AddComponent : HistoryIcon::RemoveComponent,
                            std::move(before), members, std::move(context), std::move(include_component));
    };
    return true;
}

omega::SceneDesc SceneDocument::capture_history(const HistoryMembers& members,
                                                const omega::ComponentSerializationContext& context,
                                                const HistoryComponentFilter& include_component)
{
    auto capture_context = context;
    capture_context.write_entity = [this](omega::Entity entity)
    {
        if (!m_entities.is_alive(entity) || m_excluded.contains(entity))
            throw std::invalid_argument("History references an entity outside the scene");
        return m_scene.track(entity);
    };
    omega::EntityHierarchySerializer::ComponentFilter filter;
    if (include_component)
        filter = [&](omega::Entity entity, std::type_index type)
        {
            return include_component(members.at(entity), type);
        };
    return omega::EntityHierarchySerializer::capture(members, m_entities, m_components, m_hierarchy, m_serializers,
                                                     capture_context, true, filter);
}

void SceneDocument::finish_scene_action(std::string label, HistoryIcon icon, omega::SceneDesc before,
                                        const HistoryMembers& members, omega::ComponentSerializationContext context,
                                        HistoryComponentFilter include_component)
{
    HistoryMembers surviving;
    for (const auto& [entity, id] : members)
    {
        if (m_entities.is_alive(entity))
            surviving.emplace(entity, id);
        else
            m_scene.untrack(entity);
    }

    omega::SceneDesc after;
    try
    {
        after = capture_history(surviving, context, include_component);
    }
    catch (...)
    {
        note_untracked_edit();
        throw;
    }
    auto changes = entity_changes(before, after);
    if (changes.empty())
        return;

    context.read_entity = [this](const std::string& id)
    {
        return find_entity(id);
    };
    apply({std::move(label),
           [this, changes = std::move(changes), context = std::move(context),
            include_component = std::move(include_component)](bool forward)
           {
               HistoryMembers members;
               for (const auto& change : changes)
               {
                   const auto& id = change.before ? change.before->id : change.after->id;
                   const auto entity = find_entity(id);
                   if (entity.is_valid())
                       members.emplace(entity, id);
               }

               const auto current = capture_history(members, context, include_component);
               const auto desired = apply_entity_changes(current, changes, forward);
               if (!desired)
                   return false;

               omega::SceneSerializer::reconcile(m_scene, current, *desired, members, m_entities, m_components,
                                                 m_hierarchy, m_serializers, context);
               m_history_restore_pending = true;
               return true;
           },
           icon},
          true);
}

void SceneDocument::complete_scene_action()
{
    m_history_restore_pending = false;
    if (auto complete = std::exchange(m_pending_scene_action, {}))
        complete();
}

void SceneDocument::require_assets_unused(const omega::PersistentAssetRegistry& registry,
                                          std::span<const omega::PersistentAssetId> ids) const
{
    std::unordered_set<omega::ErasedHandle, omega::ErasedHandleHash> handles;
    for (const auto& id : ids)
        if (const auto handle = registry.find_handle(id))
            handles.insert(*handle);

    omega::ComponentSerializationContext context{.write_asset = [&](omega::ErasedHandle handle) -> std::string
                                                 {
                                                     if (handles.contains(handle))
                                                         throw std::runtime_error("Asset is used by the scene");
                                                     return {};
                                                 },
                                                 .write_entity =
                                                     [](omega::Entity)
                                                 {
                                                     return std::string{};
                                                 }};
    for (const auto entity : m_entities)
    {
        if (m_excluded.contains(entity))
            continue;

        const auto* connection = m_components.get<omega::PrefabConnection>(entity);
        if (connection && handles.contains(omega::ErasedHandle::from(connection->prefab)))
            throw std::runtime_error("Prefab is linked to " + omega::entity_display_name(entity, m_components));

        m_serializers.inspect_references(m_components, entity, context);
    }
}

uint64_t SceneDocument::current_revision() const
{
    for (auto index = m_edit_cursor; index > 0; --index)
    {
        if (m_edits[index - 1].scope == HistoryScope::Scene)
            return m_edits[index - 1].revision;
    }
    return 0;
}

void SceneDocument::note_untracked_edit()
{
    ++m_untracked_revision;
}

std::optional<std::size_t> SceneDocument::saved_history_position() const
{
    if (!m_saved_revision || m_untracked_revision != m_saved_untracked_revision)
        return std::nullopt;
    if (*m_saved_revision == 0)
        return 0;

    for (std::size_t index = 0; index < m_edits.size(); ++index)
    {
        if (m_edits[index].revision == *m_saved_revision)
            return index + 1;
    }
    return std::nullopt;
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

bool SceneDocument::is_dirty() const
{
    return !m_saved_revision || current_revision() != *m_saved_revision ||
           m_untracked_revision != m_saved_untracked_revision || m_transform_edit || m_pending_scene_action;
}

void SceneDocument::replace(const omega::SceneDesc& desc, const omega::ComponentSerializationContext& context)
{
    synchronize();

    auto replacement =
        omega::SceneSerializer::instantiate(desc, m_entities, m_components, m_hierarchy, m_serializers, context);

    for (const auto& [entity, _] : m_scene.entities())
        m_entities.destroy_entity(entity);

    m_scene = std::move(replacement);
    m_transform_edit.reset();
    m_cancelled_transform_source.reset();
    m_pending_scene_action = {};
    m_history_restore_pending = false;
    m_requested_history.reset();
    m_merge_gesture = 0;
    const auto scene_edit = [](const Edit& edit)
    {
        return edit.scope == HistoryScope::Scene || edit.scope == HistoryScope::Recording;
    };
    const auto applied_scene_entries = std::count_if(m_edits.begin(), m_edits.begin() + m_edit_cursor, scene_edit);
    m_edit_cursor -= static_cast<std::size_t>(applied_scene_entries);
    std::erase_if(m_edits, scene_edit);
    m_history_error.clear();
    m_path.reset();
    m_saved_revision.reset();
    m_untracked_revision = 0;
    m_saved_untracked_revision = 0;
}

void SceneDocument::mark_saved(std::filesystem::path path)
{
    finish_transform();
    m_path = std::move(path);
    m_saved_revision = current_revision();
    m_merge_gesture = 0;
    m_saved_untracked_revision = m_untracked_revision;
}

} // namespace omega_editor
