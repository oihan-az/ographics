#ifndef OMEGA_EDITOR_VIEWPORT_TOOLBAR_HPP
#define OMEGA_EDITOR_VIEWPORT_TOOLBAR_HPP

namespace omega
{

class ComponentSystem;

} // namespace omega

namespace omega_editor
{

class CameraViewport;
class TransformGizmo;
struct ViewportRect;
struct SelectionHighlightSettings;

enum class ViewportToolbarAction
{
    None,
    ToggleExpanded,
    ToggleImmersive,
    CameraChanged
};

class ViewportToolbar
{
  public:
    ViewportToolbar(omega::ComponentSystem& components, const omega::Entity& editor_camera);

    ViewportToolbarAction render(const ViewportRect& available, CameraViewport& viewport, TransformGizmo& gizmo,
                                 SelectionHighlightSettings& highlights);

    float height() const;

  private:
    omega::ComponentSystem& m_components;
    const omega::Entity& m_editor_camera;

    void draw_camera_picker(CameraViewport& viewport, bool& changed);
    void draw_transform_tools(TransformGizmo& gizmo);
    void draw_overlay_tools(SelectionHighlightSettings& settings);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_VIEWPORT_TOOLBAR_HPP
