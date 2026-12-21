#ifndef OMEGA_EDITOR_SCENE_DOCUMENT_HPP
#define OMEGA_EDITOR_SCENE_DOCUMENT_HPP

#include <omega_scene/scene/scene_serializer.hpp>
#include <omega_serialization/asset/persistent_asset_registry.hpp>
#include <omega_scene/transform/transform.hpp>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <span>
#include <string>
#include <typeindex>
#include <vector>
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace omega
{
class TransformSystem;
} // namespace omega

namespace omega_editor
{

// The editor currently owns one authoring world; all committed world entities
// belong to its active scene except entities explicitly excluded by editor tools
class SceneDocument
{
  public:
    SceneDocument(omega::EntitySystem& entities, omega::ComponentSystem& components, omega::HierarchySystem& hierarchy,
                  const omega::ComponentSerializationRegistry& serializers);
    SceneDocument(const SceneDocument&) = delete;
    SceneDocument& operator=(const SceneDocument&) = delete;

    void exclude(omega::Entity entity);
    bool is_excluded(omega::Entity entity) const { return m_excluded.contains(entity); }
    void synchronize();
    bool rename(omega::Entity entity, const std::string& name);
    bool reparent(omega::TransformSystem& transforms, omega::Entity entity, std::optional<omega::Entity> parent);
    enum class TransformSource
    {
        Inspector,
        Gizmo
    };
    void preview_transform(omega::Entity entity, const omega::Transform& value, TransformSource source, bool active);
    bool is_transform_editing() const;
    bool cancel_transform();
    void end_transform_frame();

    enum class HistoryIcon
    {
        Component,
        Transform,
        Camera,
        Rename,
        Reparent,
        Create,
        Delete,
        DeleteHierarchy,
        Prefab,
        AddComponent,
        RemoveComponent,
        Material,
        RenderFeature
    };

    enum class HistoryScope
    {
        Scene,
        Asset,
        Pipeline,
        Recording
    };
    void end_history_frame(uint32_t active_control);
    void forget_pipeline_history();
    void forget_recording_history();
    bool record_recording_edit(std::string label, std::function<bool(bool)> replay);
    uint64_t pipeline_configuration_revision() const { return m_pipeline_configuration_revision; }
    bool record_applied_edit(std::string label, std::function<bool(bool)> replay, HistoryIcon icon, HistoryScope scope,
                             uint32_t gesture, std::type_index item_type = typeid(void));

    bool record_asset_lifecycle(std::string label, std::function<bool(bool)> replay, HistoryIcon icon,
                                bool already_applied);

    void request_history(bool forward);
    void replay_requested_history();

    bool undo();
    bool redo();
    std::size_t history_position() const;
    std::size_t history_size() const;
    const std::string& history_label(std::size_t index) const;
    HistoryIcon history_icon(std::size_t index) const;
    std::type_index history_item_type(std::size_t index) const;
    const std::string& history_error() const;
    std::optional<std::size_t> saved_history_position() const;
    void note_untracked_edit();

    bool record_entity_edit(std::string label, omega::Entity entity, std::function<bool(omega::Entity, bool)> replay,
                            HistoryIcon icon = HistoryIcon::Component, bool already_applied = false,
                            uint32_t gesture = 0, std::type_index item_type = typeid(void));

    omega::Entity create_entity();
    bool record_created_entities(std::string label, HistoryIcon icon,
                                 const std::function<std::vector<omega::Entity>()>& create);
    bool delete_entity(omega::Entity entity, bool include_descendants);
    bool record_component_structure(std::string label, omega::Entity entity, std::type_index type, bool adding,
                                    const std::function<void()>& action);
    void complete_scene_action();
    void require_assets_unused(const omega::PersistentAssetRegistry& registry,
                               std::span<const omega::PersistentAssetId> ids) const;

    const std::optional<std::filesystem::path>& path() const;
    const omega::Scene& scene() const;

    omega::SceneDesc capture(const omega::ComponentSerializationContext& context);
    bool is_dirty() const;

    // All operations use committed world state; the caller advances ECS normally
    // A replacement is decoded and queued before the old scene is destroyed
    void replace(const omega::SceneDesc& desc, const omega::ComponentSerializationContext& context);
    void mark_saved(std::filesystem::path path);

  private:
    std::optional<bool> m_requested_history;
    std::string m_history_error;
    bool replay_at(std::size_t index, bool forward);

    using Replay = std::function<bool(bool forward)>;
    struct Edit
    {
        std::string label;
        Replay replay;
        HistoryIcon icon = HistoryIcon::Component;
        uint64_t revision = 0;
        HistoryScope scope = HistoryScope::Scene;
        uint32_t gesture = 0;
        std::type_index item_type = typeid(void);
        Replay initial_replay;
    };

    using HistoryComponentFilter = std::function<bool(const std::string&, std::type_index)>;
    using HistoryMembers = std::unordered_map<omega::Entity, std::string, omega::EntityHash>;

    omega::Entity find_entity(const std::string& id) const;
    bool begin_scene_action();
    omega::SceneDesc capture_history(const HistoryMembers& members, const omega::ComponentSerializationContext& context,
                                     const HistoryComponentFilter& include_component);
    void finish_scene_action(std::string label, HistoryIcon icon, omega::SceneDesc before,
                             const HistoryMembers& members, omega::ComponentSerializationContext context,
                             HistoryComponentFilter include_component = {});
    std::function<void()> m_pending_scene_action;
    bool m_history_restore_pending = false;

    struct TransformEdit
    {
        omega::Entity entity;
        omega::Transform before;
        omega::Transform after;
        TransformSource source;
        bool active_this_frame = false;
    };

    bool apply(Edit edit, bool already_applied = false);
    void forget_history_scope(HistoryScope scope);
    void finish_transform();
    omega::Transform* editable_transform(omega::Entity entity);
    void write_transform(omega::Entity entity, omega::Transform& transform, const omega::Transform& value);
    std::optional<TransformEdit> m_transform_edit;
    std::optional<TransformSource> m_cancelled_transform_source;
    uint64_t current_revision() const;

    std::vector<Edit> m_edits;
    std::size_t m_edit_cursor = 0;
    uint32_t m_merge_gesture = 0;
    uint64_t m_pipeline_configuration_revision = 0;

    omega::EntitySystem& m_entities;
    omega::ComponentSystem& m_components;
    omega::HierarchySystem& m_hierarchy;
    const omega::ComponentSerializationRegistry& m_serializers;

    omega::Scene m_scene;
    std::unordered_set<omega::Entity, omega::EntityHash> m_excluded;
    std::optional<std::filesystem::path> m_path;
    uint64_t m_next_revision = 1;
    std::optional<uint64_t> m_saved_revision;
    uint64_t m_untracked_revision = 0;
    uint64_t m_saved_untracked_revision = 0;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCENE_DOCUMENT_HPP
