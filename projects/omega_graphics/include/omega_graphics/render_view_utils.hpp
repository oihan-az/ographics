#ifndef OMEGA_RENDER_VIEW_UTILS_HPP
#define OMEGA_RENDER_VIEW_UTILS_HPP

#include <omega_graphics/render_view.hpp>
#include <omega_graphics/render_view_pose.hpp>

#include <omega_graphics/camera/camera_system.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega_scene/transform/transform_system.hpp>

namespace omega
{

inline RenderView make_render_view(Entity camera, CameraType camera_type, CameraSystem& cameras)
{
    const CameraData data = cameras.get_camera_data(camera, camera_type);

    return {data.view_projection};
}

inline RenderViewPose make_render_view_pose(Entity camera, TransformSystem& transforms)
{
    const Matrix4& world = transforms.get_world_matrix(camera);

    RenderViewPose pose{};

    pose.position = Vector3(world[3]);
    pose.forward = normalize(Vector3(world * Vector4(0.0f, 0.0f, -1.0f, 0.0f)));

    return pose;
}

} // namespace omega

#endif // OMEGA_RENDER_VIEW_UTILS_HPP
