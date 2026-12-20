#include <omega_editor/scene/scene_document.hpp>

#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_scene/transform/transform_system.hpp>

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

void sort_by_identity(omega::SceneDesc& desc)
{
    std::sort(desc.entities.begin(), desc.entities.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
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

bool same_scene(omega::SceneDesc a, omega::SceneDesc b)
{
    sort_by_identity(a);
    sort_by_identity(b);
    return a == b;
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
    if (!m_entities.is_alive(entity) || m_excluded.contains(entity))
        return false;

    if (parent)
    {
        if (!m_entities.is_alive(*parent) || m_excluded.contains(*parent) || m_hierarchy.get_parent(entity) == *parent)
            return false;
        return record_scene_action(
            "Reparent Entity", [&] { return transforms.set_parent_keep_world(entity, *parent); },
            HistoryIcon::Reparent);
    }

    return m_hierarchy.has_parent(entity) &&
           record_scene_action(
               "Move Entity to Root", [&] { return transforms.clear_parent_keep_world(entity); },
               HistoryIcon::Reparent);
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
    if (m_pending_scene_action || m_history_restore_pending)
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
    const auto first_pending = m_edits.begin() + m_edit_cursor;
    const auto applied_pipeline_entries = std::count_if(m_edits.begin(), first_pending, [](const Edit& edit)
                                                        { return edit.scope == HistoryScope::Pipeline; });
    m_edit_cursor -= static_cast<std::size_t>(applied_pipeline_entries);
    std::erase_if(m_edits, [](const Edit& edit) { return edit.scope == HistoryScope::Pipeline; });
    m_merge_gesture = 0;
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

std::optional<omega::Entity> SceneDocument::remapped_entity(omega::Entity entity) const
{
    const auto found = m_history_remap.find(entity);
    return found == m_history_remap.end() ? std::nullopt : std::optional{found->second};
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

bool SceneDocument::record_scene_action(std::string label, const std::function<bool()>& action, HistoryIcon icon)
{
    if (m_pending_scene_action || m_history_restore_pending)
        return false;

    finish_transform();
    auto context = history_asset_context();
    auto before = capture(context);
    PendingSceneAction pending{std::move(label), icon, std::move(before), std::move(context)};
    if (!action())
        return false;

    m_pending_scene_action.emplace(std::move(pending));
    return true;
}

void SceneDocument::complete_scene_action()
{
    m_history_restore_pending = false;
    m_history_remap.clear();
    auto pending = std::exchange(m_pending_scene_action, std::nullopt);
    if (!pending)
        return;

    omega::SceneDesc after;
    try
    {
        after = capture(pending->context);
    }
    catch (...)
    {
        restore_history_scene(pending->before, pending->context);
        throw;
    }
    if (same_scene(pending->before, after))
        return;

    apply({std::move(pending->label),
           [this, before = std::move(pending->before), after = std::move(after),
            context = std::move(pending->context)](bool forward)
           {
               // Protect edits that were made outside this history entry
               if (!same_scene(capture(context), forward ? before : after))
                   return false;

               restore_history_scene(forward ? after : before, context);
               return true;
           },
           pending->icon},
          true);
}

void SceneDocument::restore_history_scene(const omega::SceneDesc& desc,
                                          const omega::ComponentSerializationContext& context)
{
    auto replacement =
        omega::SceneSerializer::instantiate(desc, m_entities, m_components, m_hierarchy, m_serializers, context);

    std::unordered_map<std::string_view, omega::Entity> restored;
    try
    {
        for (const auto& [entity, id] : replacement.entities())
            restored.emplace(id, entity);

        for (const auto& [entity, id] : m_scene.entities())
        {
            if (const auto found = restored.find(id); found != restored.end())
                m_history_remap.emplace(entity, found->second);
        }
    }
    catch (...)
    {
        m_history_remap.clear();
        for (const auto& [entity, _] : replacement.entities())
            m_entities.destroy_entity(entity);
        throw;
    }

    for (const auto& [entity, _] : m_scene.entities())
        m_entities.destroy_entity(entity);

    m_scene = std::move(replacement);
    m_history_restore_pending = true;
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
    m_pending_scene_action.reset();
    m_history_restore_pending = false;
    m_requested_history.reset();
    m_merge_gesture = 0;
    m_history_remap.clear();
    const auto scene_edit = [](const Edit& edit)
    {
        return edit.scope == HistoryScope::Scene;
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
