#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_CAMERA_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_CAMERA_HPP

#include <omega_graphics/render_view.hpp>
#include <omega_graphics/render_view_pose.hpp>
#include <omega/core/math/vector4.hpp>

#include <cstddef>
#include <type_traits>

namespace omega
{

struct alignas(16) GpuCamera
{
    Matrix4 view_projection{1.0f};
    Matrix4 inverse_view_projection{1.0f};
    Vector4 position{0.0f, 0.0f, 0.0f, 1.0f};
    Vector4 forward{0.0f, 0.0f, -1.0f, 0.0f};
};

static_assert(std::is_standard_layout_v<GpuCamera> && std::is_trivially_copyable_v<GpuCamera>);
static_assert(sizeof(GpuCamera) == 160);
static_assert(offsetof(GpuCamera, view_projection) == 0);
static_assert(offsetof(GpuCamera, inverse_view_projection) == 64);
static_assert(offsetof(GpuCamera, position) == 128);
static_assert(offsetof(GpuCamera, forward) == 144);

inline GpuCamera make_gpu_camera(const RenderView& view, const RenderViewPose& pose)
{
    return {view.view_projection, omega::inverse(view.view_projection), Vector4(pose.position, 1.0f),
            Vector4(pose.forward, 0.0f)};
}

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_CAMERA_HPP
