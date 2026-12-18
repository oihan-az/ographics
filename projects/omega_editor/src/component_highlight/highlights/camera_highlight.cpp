#include <omega_editor/component_highlight/component_highlight_context.hpp>
#include <omega_editor/component_highlight/highlights/camera_highlight.hpp>
#include <omega_editor/rendering/highlight_draw_list.hpp>

#include <omega_graphics/camera/camera.hpp>
#include <omega_graphics/camera/matrix_camera.hpp>

#include <cmath>

namespace omega_editor
{

namespace
{

void draw_camera_frustum(const omega::Matrix4& projection, ComponentHighlightContext& context)
{
    const float determinant = omega::determinant(projection);

    if (!std::isfinite(determinant) || determinant == 0.0f)
    {
        return;
    }

    const omega::Matrix4 world_from_clip = context.world_matrix * omega::inverse(projection);

    context.draw.frustum(world_from_clip, context.color);
}

} // namespace

void highlight_perspective_camera(const omega::PerspectiveCamera& camera, ComponentHighlightContext& context)
{
    if (context.is_view_camera(omega::CameraType::Perspective))
    {
        return;
    }

    const omega::Matrix4 projection = omega::mtx_perspective_projection(camera);

    draw_camera_frustum(projection, context);
}

void highlight_orthogonal_camera(const omega::OrthogonalCamera& camera, ComponentHighlightContext& context)
{
    if (context.is_view_camera(omega::CameraType::Orthographic))
    {
        return;
    }

    const omega::Matrix4 projection = omega::mtx_orthogonal_projection(camera);

    draw_camera_frustum(projection, context);
}

} // namespace omega_editor
