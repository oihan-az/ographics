#ifndef OMEGA_GPU_LIGHT_DATA_HPP
#define OMEGA_GPU_LIGHT_DATA_HPP

#include <omega_graphics/resources/gpu_component_data.hpp>

#include <omega/core/math/vector4.hpp>
#include <omega/core/math/matrix4.hpp>

#include <omega_lights/lighting/directional_light.hpp>
#include <omega_lights/lighting/point_light.hpp>
#include <omega_lights/lighting/spot_light.hpp>

#include <omega_scene/transform/transform_system.hpp>

namespace omega
{

template <> struct GpuComponentData<DirectionalLight>
{
    Vector4 direction{0.0f};
    Vector4 color_intensity{0.0f};
};

template <> struct GpuComponentData<PointLight>
{
    Vector4 position_range{0.0f};
    Vector4 color_intensity{0.0f};
};

template <> struct GpuComponentData<SpotLight>
{
    Vector4 position_range{0.0f};
    Vector4 direction{0.0f};
    Vector4 color_intensity{0.0f};
    Vector4 outer_inner_cos{0.0f};
};

inline GpuComponentData<DirectionalLight> gpu_component_data(const DirectionalLight& light,
                                                             const Matrix4& m2w = Matrix4{1.0f})
{
    GpuComponentData<DirectionalLight> result{};

    result.direction = Vector4(normalize(Vector3(m2w * Vector4(0.0f, 0.0f, -1.0f, 0.0f))), 0.0f);
    result.color_intensity = Vector4(light.color, light.intensity);

    return result;
}

inline GpuComponentData<DirectionalLight> gpu_component_data(const DirectionalLight& light, Entity entity,
                                                             TransformSystem& transforms)
{
    return gpu_component_data(light, transforms.get_world_matrix(entity));
}

inline GpuComponentData<PointLight> gpu_component_data(const PointLight& light, const Matrix4& m2w = Matrix4{1.0f})
{
    GpuComponentData<PointLight> result{};

    result.position_range = Vector4(Vector3(m2w[3]), light.range);
    result.color_intensity = Vector4(light.color, light.intensity);

    return result;
}

inline GpuComponentData<PointLight> gpu_component_data(const PointLight& light, Entity entity,
                                                       TransformSystem& transforms)
{
    return gpu_component_data(light, transforms.get_world_matrix(entity));
}

inline GpuComponentData<SpotLight> gpu_component_data(const SpotLight& light, const Matrix4& m2w = Matrix4{1.0f})
{
    GpuComponentData<SpotLight> result{};

    result.position_range = Vector4(Vector3(m2w[3]), light.range);
    result.direction = Vector4(normalize(Vector3(m2w * Vector4(0.0f, 0.0f, -1.0f, 0.0f))), 0.0f);
    result.color_intensity = Vector4(light.color, light.intensity);
    result.outer_inner_cos =
        Vector4(std::cos(light.outer_angle * 0.5f), std::cos(light.inner_angle * 0.5f), 0.0f, 0.0f);

    return result;
}

inline GpuComponentData<SpotLight> gpu_component_data(const SpotLight& light, Entity entity,
                                                      TransformSystem& transforms)
{
    return gpu_component_data(light, transforms.get_world_matrix(entity));
}

struct GpuLightCounts
{
    uint32_t directional_light_count = 0;
    uint32_t point_light_count = 0;
    uint32_t spot_light_count = 0;
    uint32_t padding = 0;
};

static_assert(sizeof(GpuLightCounts) == 16);

} // namespace omega

#endif // OMEGA_GPU_LIGHT_DATA_HPP
