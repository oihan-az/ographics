#ifndef OMEGA_EDITOR_PREFAB_INSPECTOR_HPP
#define OMEGA_EDITOR_PREFAB_INSPECTOR_HPP

#include <omega_scene/prefab/prefab_handle.hpp>
#include <omega_editor/component_editor/component_editor_context.hpp>
#include <memory>
#include <optional>

namespace omega
{

class PrefabSystem;
class ComponentSerializationRegistry;

} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;
class SceneDocument;
class ComponentEditorRegistry;

class PrefabInspector
{
  public:
    PrefabInspector(omega::PrefabSystem& prefabs, const omega::ComponentSerializationRegistry& serializers,
                    SceneDocument& document, ComponentEditorRegistry& editors);
    ~PrefabInspector();

    void set_context(ComponentEditorContext context);
    bool is_editing() const { return static_cast<bool>(m_edit); }
    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    void render(omega::PrefabHandle handle);

  private:
    struct Edit;

    void render_editor();

    omega::PrefabSystem& m_prefabs;
    const omega::ComponentSerializationRegistry& m_serializers;
    SceneDocument& m_document;
    ComponentEditorRegistry& m_editors;
    std::optional<ComponentEditorContext> m_context;
    std::unique_ptr<Edit> m_edit;
    std::string m_open_error;

    RenderedThumbnailCache* m_thumbnails = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREFAB_INSPECTOR_HPP
