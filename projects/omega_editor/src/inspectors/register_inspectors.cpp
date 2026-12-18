#include <omega_editor/editor.hpp>

#include <imgui.h>

namespace omega_editor
{

namespace
{

class ScopedInspectorId
{
  public:
    explicit ScopedInspectorId(const char* id) { ImGui::PushID(id); }
    explicit ScopedInspectorId(int id) { ImGui::PushID(id); }
    ~ScopedInspectorId() { ImGui::PopID(); }

    ScopedInspectorId(const ScopedInspectorId&) = delete;
    ScopedInspectorId& operator=(const ScopedInspectorId&) = delete;
};

} // namespace

void Editor::register_inspectors()
{
    m_inspectors.register_inspector<omega::Entity>("EntityInspector",
                                                   {.matches = {},
                                                    .render =
                                                        [this](omega::Entity entity)
                                                    {
                                                        const ScopedInspectorId scope("EntityInspector");
                                                        m_entity_inspector.render(entity);
                                                        return true;
                                                    },
                                                    .reset =
                                                        [this]
                                                    {
                                                        // Popup identifiers must use the same scope as rendering
                                                        const ScopedInspectorId scope("EntityInspector");
                                                        m_entity_inspector.reset();
                                                    }});

    m_inspectors.register_inspector<omega::Entity>(
        "EditorCameraInspector", {.priority = 10,
                                  .matches = [this](omega::Entity entity) { return entity == m_camera_entity; },
                                  .render =
                                      [this](omega::Entity entity)
                                  {
                                      const ScopedInspectorId scope("EditorCameraInspector");
                                      m_camera_inspector.render(entity);
                                      return true;
                                  },
                                  .reset = {}});

    m_inspectors.register_inspector<omega::AssetId>(
        "AssetInspector", {.matches = {},
                           .render =
                               [this](const omega::AssetId& asset)
                           {
                               const ScopedInspectorId scope("AssetInspector");
                               const ScopedInspectorId type(asset.type.name());
                               const ScopedInspectorId index(static_cast<int>(asset.index));
                               const ScopedInspectorId generation(static_cast<int>(asset.generation));

                               return m_asset_selection.inspect(asset);
                           },
                           .reset = {}});
}

} // namespace omega_editor
