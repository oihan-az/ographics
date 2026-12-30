#ifndef OMEGA_GPU_ATMOSPHERE_VIEW_HPP
#define OMEGA_GPU_ATMOSPHERE_VIEW_HPP

#include <omega_atmosphere/resources/gpu_atmosphere_data.hpp>

namespace omega
{

struct GpuAtmosphereView
{
    Vector4 planet, scattering, settings;
    Vector4 origin, sun_direction, incident_light;
    Vector4 horizontal, vertical;
};
static_assert(sizeof(GpuAtmosphereView) == 128);

inline GpuAtmosphereView gpu_atmosphere_view(const GpuAtmosphereData& data, const Matrix4& view_projection)
{
    // Homogeneous far minus near gives a linear ray basis without dividing by the far-plane w
    const auto inv = omega::inverse(view_projection);
    const auto ray = [&](const Vector4& column)
    {
        return Vector3(inv[2]) * column.w - Vector3(column) * inv[2].w;
    };
    const auto center = ray(inv[3]);

    // Pack the center in three spare lanes to fit the 128-byte push constant budget
    GpuAtmosphereView result{};
    result.planet = data.planet;
    result.scattering = data.scattering;
    result.settings = data.settings;
    result.origin = data.camera_position;
    result.sun_direction = Vector4(Vector3(data.sun_direction), center.x);
    result.incident_light = data.sun_radiance;
    result.horizontal = Vector4(ray(inv[0]), center.y);
    result.vertical = Vector4(ray(inv[1]), center.z);
    return result;
}

} // namespace omega

#endif // OMEGA_GPU_ATMOSPHERE_VIEW_HPP
