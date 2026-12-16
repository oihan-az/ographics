#ifndef OMEGA_SHADOW_LOD_HPP
#define OMEGA_SHADOW_LOD_HPP

#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector3.hpp>

#include <cstdint>

namespace omega
{

struct ShadowLodSettings
{
    bool enabled = true;

    uint32_t min_resolution = 128;

    float resolution_scale = 1.0f;

    float upgrade_threshold = 1.1f;
    float downgrade_threshold = 0.75f;

    uint32_t downgrade_delay_frames = 30;

    // Shadow culling
    bool culling_enabled = true;

    float cull_threshold = 16.0f;
    float restore_threshold = 24.0f;

    uint32_t cull_delay_frames = 10;
};

struct ShadowLodCamera
{
    Matrix4 view{1.0f};
    Matrix4 projection{1.0f};

    float near_plane = 0.1f;
    float far_plane = 100.0f;

    uint32_t width = 0;
    uint32_t height = 0;
};

struct ShadowLodState
{
    bool initialized = false;

    float projected_extent = 0.0f;

    uint32_t desired_resolution = 0;

    uint32_t downgrade_candidate = 0;
    uint32_t downgrade_frames = 0;

    uint32_t cull_frames = 0;
};

float projected_point_light_extent(const ShadowLodCamera& camera, const Vector3& position, float range);
float projected_spot_light_extent(const ShadowLodCamera& camera, const Matrix4& light_world, float range,
                                  float outer_angle);

uint32_t update_shadow_lod(ShadowLodState& state, const ShadowLodSettings& settings, float projected_extent,
                           uint32_t min_resolution, uint32_t max_resolution);

} // namespace omega

#endif // OMEGA_SHADOW_LOD_HPP
