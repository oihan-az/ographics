#ifndef OMEGA_EDITOR_SCENE_DOCUMENT_HPP
#define OMEGA_EDITOR_SCENE_DOCUMENT_HPP

#include <omega_scene/scene/scene_serializer.hpp>

#include <chrono>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>
#include <optional>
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
    void synchronize();
    bool rename(omega::Entity entity, const std::string& name);
    bool reparent(omega::TransformSystem& transforms, omega::Entity entity, std::optional<omega::Entity> parent);
    void undo();
    void redo();

    const std::optional<std::filesystem::path>& path() const;
    const omega::Scene& scene() const;

    omega::SceneDesc capture(const omega::ComponentSerializationContext& context);
    bool has_changes(const omega::ComponentSerializationContext& context);
    void refresh_dirty_state(const omega::ComponentSerializationContext& context);
    bool is_dirty() const;

    // All operations use committed world state; the caller advances ECS normally
    // A replacement is decoded and queued before the old scene is destroyed
    void replace(const omega::SceneDesc& desc, const omega::ComponentSerializationContext& context);
    void mark_saved(std::filesystem::path path, omega::SceneDesc saved);

  private:
    using Edit = std::function<bool(bool forward)>;

    bool apply(Edit edit);
    void invalidate_dirty_state();

    std::vector<Edit> m_edits;
    std::size_t m_edit_cursor = 0;

    omega::EntitySystem& m_entities;
    omega::ComponentSystem& m_components;
    omega::HierarchySystem& m_hierarchy;
    const omega::ComponentSerializationRegistry& m_serializers;

    omega::Scene m_scene;
    std::unordered_set<omega::Entity, omega::EntityHash> m_excluded;
    std::optional<std::filesystem::path> m_path;
    std::optional<omega::SceneDesc> m_saved;
    bool m_dirty = true;
    std::chrono::steady_clock::time_point m_next_dirty_check{};
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCENE_DOCUMENT_HPP
