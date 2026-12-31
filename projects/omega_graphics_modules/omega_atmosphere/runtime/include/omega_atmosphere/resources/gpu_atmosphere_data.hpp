#ifndef OMEGA_GPU_ATMOSPHERE_DATA_HPP
#define OMEGA_GPU_ATMOSPHERE_DATA_HPP

#include <omega_graphics/resources/gpu_component_data.hpp>
#include <omega_lights/resources/gpu_light_data.hpp>

#include <omega_atmosphere/atmosphere/atmosphere.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_scene/transform/transform_system.hpp>

namespace omega
{

struct GpuAtmosphereData
{
    Vector4 camera_position{0.0f};
    Vector4 sun_direction{0.0f};
    Vector4 sun_radiance{0.0f};
    Vector4 planet{0.0f};
    Vector4 scattering{0.0f};
    Vector4 settings{0.0f};
};

inline GpuAtmosphereData gpu_atmosphere_data(const AtmosphereSettings& atmosphere,
                                             const GpuComponentData<DirectionalLight>& sun_data,
                                             const Vector3& observer)
{
    GpuAtmosphereData result{};

    // Sun
    result.sun_direction = -sun_data.direction;
    result.sun_radiance = Vector4(Vector3(sun_data.color_intensity) * sun_data.color_intensity.w, 0.0f);

    // Convert the observer from world coordinates to the planet-centered frame
    Vector3 atmosphere_position = observer + Vector3(0.0f, atmosphere.planet_radius + atmosphere.ground_offset, 0.0f);
    const float min_radius = atmosphere.planet_radius + 1.0f;
    const float radius = length(atmosphere_position);
    if (radius < min_radius)
    {
        atmosphere_position =
            radius > 0.0001f ? atmosphere_position * (min_radius / radius) : Vector3(0.0f, min_radius, 0.0f);
    }

    result.camera_position = Vector4(atmosphere_position, 0.0f);

    // Planet
    result.planet = Vector4(atmosphere.planet_radius, atmosphere.atmosphere_radius, atmosphere.rayleigh_scale_height,
                            atmosphere.mie_scale_height);

    // Scattering
    result.scattering = Vector4(atmosphere.rayleigh_scattering, atmosphere.mie_scattering);
    result.settings = Vector4(atmosphere.mie_anisotropy, static_cast<float>(atmosphere.view_samples),
                              static_cast<float>(atmosphere.sun_samples), 0.0f);

    return result;
}

inline GpuAtmosphereData gpu_atmosphere_data(const AtmosphereSettings& atmosphere, const DirectionalLight& sun,
                                             Entity sun_entity, const Vector3& observer, TransformSystem& transforms)
{
    return gpu_atmosphere_data(atmosphere, gpu_component_data(sun, sun_entity, transforms), observer);
}

inline GpuAtmosphereData gpu_atmosphere_data(const AtmosphereSettings& atmosphere, const DirectionalLight& sun,
                                             Entity sun_entity, Entity camera_entity, TransformSystem& transforms)
{
    const Vector3 observer = Vector3(transforms.get_world_matrix(camera_entity)[3]);
    return gpu_atmosphere_data(atmosphere, sun, sun_entity, observer, transforms);
}

} // namespace omega

#endif // OMEGA_GPU_ATMOSPHERE_DATA_HPP
