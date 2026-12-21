#ifndef OMEGA_EDITOR_PREFAB_INSPECTOR_HPP
#define OMEGA_EDITOR_PREFAB_INSPECTOR_HPP

#include <omega_scene/prefab/prefab_handle.hpp>
#include <omega_editor/editing_world.hpp>
#include <memory>
#include <optional>
#include <omega_serialization/asset/asset_reference.hpp>
#include <span>
#include <string_view>

namespace omega
{

class PrefabSystem;
class GraphicsAssetSystem;
class PersistentAssetRegistry;
class ComponentSerializationRegistry;

} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;
class SceneDocument;

class PrefabInspector
{
  public:
    PrefabInspector(omega::PrefabSystem& prefabs, const omega::ComponentSerializationRegistry& serializers,
                    SceneDocument& document);
    ~PrefabInspector();

    std::optional<omega::PrefabHandle> take_edit_request();
    void begin_edit(omega::PrefabHandle handle, const omega::GraphicsAssetSystem& assets,
                    PreviewEnvironment environment);
    void end_edit();
    EditingWorld world() const;
    omega::Entity root() const;
    std::string_view name() const;
    bool dirty() const;
    void update();
    void apply();
    void require_assets_unused(const omega::PersistentAssetRegistry& registry,
                               std::span<const omega::PersistentAssetId> ids) const;
    bool is_editing() const { return static_cast<bool>(m_edit); }
    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    void render(omega::PrefabHandle handle);

  private:
    struct Edit;

    omega::PrefabSystem& m_prefabs;
    const omega::ComponentSerializationRegistry& m_serializers;
    SceneDocument& m_document;
    std::optional<omega::PrefabHandle> m_requested;
    std::unique_ptr<Edit> m_edit;

    RenderedThumbnailCache* m_thumbnails = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREFAB_INSPECTOR_HPP
