#ifndef OMEGA_SHADOW_CASCADES_HPP
#define OMEGA_SHADOW_CASCADES_HPP

#include <omega/core/math/matrix4.hpp>

#include <cstdint>
#include <vector>

namespace omega
{

enum class CascadeSplitMode : uint32_t
{
    Practical,
    Manual
};

struct ShadowCascadeSettings
{
    uint32_t count = 4;

    // Cascade 0 uses the base resolution
    // Subsequent resolutions are scaled by this factor
    float resolution_scale = 0.5f;

    CascadeSplitMode split_mode = CascadeSplitMode::Practical;

    // 0 = linear, 1 = logarithmic
    float split_lambda = 0.5f;

    // Camera-space distances.
    // For N cascades: N - 1 internal split distances
    std::vector<float> manual_splits;

    // Fraction of each following cascade's depth interval
    // covered by the previous cascade's extension
    float blend_fraction = 0.1f;

    // Maximum distance from receivers toward the light
    // to search for relevant shadow casters
    float max_occluder_distance = 200.0f;

    // Maximum distance to receive shadows
    float max_shadow_distance = 200.0f;
};

struct ShadowCascade
{
    uint32_t resolution = 0;

    // Logical camera-space depth interval
    float near_distance = 0.0f;
    float far_distance = 0.0f;
    float render_far_distance = 0.0f;
};

std::vector<ShadowCascade> calculate_shadow_cascades(ShadowCascadeSettings& settings, uint32_t base_resolution,
                                                     float camera_near_plane, float camera_far_plane);

struct ShadowCascadeProjection
{
    Matrix4 view_projection;

    float near_plane = 0.0f;
    float far_plane = 0.0f;
    float half_extent = 0.0f;
};

ShadowCascadeProjection calculate_shadow_cascade_projection(const ShadowCascade& cascade, 
                                                            const Matrix4& camera_world, const Matrix4& camera_projection,
                                                            const Quaternion& light_rotation,
                                                            float max_occluder_distance);

} // namespace omega

#endif // OMEGA_SHADOW_CASCADES_HPP