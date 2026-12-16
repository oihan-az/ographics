#ifndef OMEGA_EDITOR_CAMERA_HIGHLIGHT_HPP
#define OMEGA_EDITOR_CAMERA_HIGHLIGHT_HPP

namespace omega
{

struct PerspectiveCamera;
struct OrthogonalCamera;

} // namespace omega

namespace omega_editor
{

struct ComponentHighlightContext;

void highlight_perspective_camera(const omega::PerspectiveCamera& camera, ComponentHighlightContext& context);

void highlight_orthogonal_camera(const omega::OrthogonalCamera& camera, ComponentHighlightContext& context);

} // namespace omega_editor

#endif // OMEGA_EDITOR_CAMERA_HIGHLIGHT_HPP
