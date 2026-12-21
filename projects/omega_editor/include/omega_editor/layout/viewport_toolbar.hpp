#ifndef OMEGA_EDITOR_VIEWPORT_TOOLBAR_HPP
#define OMEGA_EDITOR_VIEWPORT_TOOLBAR_HPP

#include <omega_ecs/entity/entity.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace omega
{

class ComponentSystem;
class ScenePipelineRegistry;

} // namespace omega

namespace omega_editor
{

class CameraViewport;
class DebugVisualizationRegistry;
class TransformGizmo;
struct ViewportRect;
struct SelectionHighlightSettings;

enum class ViewportToolbarAction
{
    None,
    ToggleExpanded,
    ToggleImmersive,
    CameraChanged,
    InspectPipeline
};

class ViewportToolbar
{
  public:
    ViewportToolbar(omega::ComponentSystem& components, const omega::Entity& editor_camera);
    void set_world(omega::ComponentSystem& components, omega::Entity editor_camera);

    ViewportToolbarAction render(const ViewportRect& available, CameraViewport& viewport, TransformGizmo& gizmo,
                                 SelectionHighlightSettings& highlights, const omega::ScenePipelineRegistry& pipelines,
                                 std::string_view active_pipeline, std::optional<std::string>& requested_pipeline,
                                 DebugVisualizationRegistry* visualizations, bool allow_pipeline_selection);

    float height() const;

  private:
    omega::ComponentSystem* m_components;
    omega::Entity m_editor_camera;

    void draw_camera_picker(CameraViewport& viewport, bool& changed);
    bool draw_scene_pipeline_picker(const omega::ScenePipelineRegistry& pipelines, std::string_view active_pipeline,
                                    std::optional<std::string>& requested_pipeline, bool allow_edit);
    void draw_transform_tools(TransformGizmo& gizmo);
    void draw_overlay_tools(SelectionHighlightSettings& settings);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_VIEWPORT_TOOLBAR_HPP
