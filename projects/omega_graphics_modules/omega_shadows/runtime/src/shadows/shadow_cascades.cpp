#include <omega_shadows/shadows/shadow_cascades.hpp>

#include <omega_graphics/frustum/frustum.hpp>
#include <omega/core/math/matrix_transform.hpp>
#include <omega/core/math/matrix_projection.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace omega
{

namespace
{

void validate_cascade_settings(ShadowCascadeSettings& settings, uint32_t& base_resolution, float& camera_near_plane,
                               float& camera_far_plane)
{
    if (!std::isfinite(camera_near_plane) || camera_near_plane <= 0.0f)
        camera_near_plane = 0.01f;

    if (std::isnan(camera_far_plane) || camera_far_plane <= camera_near_plane)
        camera_far_plane = camera_near_plane + 1000.0f;

    if (base_resolution == 0)
        base_resolution = 1;

    settings.count = std::max(settings.count, 1u);

    if (!std::isfinite(settings.max_shadow_distance) || settings.max_shadow_distance <= camera_near_plane)
        settings.max_shadow_distance = camera_near_plane + 200.0f;

    if (!std::isfinite(settings.resolution_scale))
        settings.resolution_scale = 1.0f;

    settings.resolution_scale = std::clamp(settings.resolution_scale, 0.01f, 1.0f);

    if (!std::isfinite(settings.split_lambda))
        settings.split_lambda = 0.5f;

    settings.split_lambda = std::clamp(settings.split_lambda, 0.0f, 1.0f);

    if (!std::isfinite(settings.blend_fraction))
        settings.blend_fraction = 0.0f;

    settings.blend_fraction = std::clamp(settings.blend_fraction, 0.0f, 1.0f);

    if (!std::isfinite(settings.max_occluder_distance))
        settings.max_occluder_distance = 0.0f;

    settings.max_occluder_distance = std::max(settings.max_occluder_distance, 0.0f);

    if (settings.split_mode != CascadeSplitMode::Practical && settings.split_mode != CascadeSplitMode::Manual)
        settings.split_mode = CascadeSplitMode::Practical;

    const float far_plane = std::min(settings.max_shadow_distance, camera_far_plane);
    if (settings.split_mode != CascadeSplitMode::Manual)
        return;

    // Rebuild manual boundaries only if their count is wrong
    if (settings.manual_splits.size() != settings.count - 1)
    {
        settings.manual_splits.resize(settings.count - 1);
        for (uint32_t i = 1; i < settings.count; ++i)
        {
            const double t = static_cast<double>(i) / settings.count;
            settings.manual_splits[i - 1] = static_cast<float>(
                static_cast<double>(camera_near_plane) + (static_cast<double>(far_plane) - camera_near_plane) * t);
        }
    }

    // Enforce strictly increasing float boundaries
    float previous = camera_near_plane;

    for (size_t i = 0; i < settings.manual_splits.size(); ++i)
    {
        float& split = settings.manual_splits[i];

        const float minimum = std::nextafter(previous, std::numeric_limits<float>::infinity());
        if (!(minimum < far_plane))
        {
            settings.count = static_cast<uint32_t>(i + 1);
            settings.manual_splits.resize(i);
            break;
        }

        if (!std::isfinite(split) || split < minimum)
            split = minimum;

        if (split >= far_plane)
        {
            // Leave room for this and all following splits
            const size_t remaining = settings.manual_splits.size() - i;
            const double t = 1.0 / static_cast<double>(remaining + 1);
            split = static_cast<float>(static_cast<double>(previous) + (static_cast<double>(far_plane) - previous) * t);
            split = std::max(split, minimum);
        }

        if (split >= far_plane)
        {
            settings.count = static_cast<uint32_t>(i + 1);
            settings.manual_splits.resize(i);
            break;
        }

        previous = split;
    }
}

float practical_split(float near_plane, float far_plane, uint32_t index, uint32_t count, float lambda)
{
    const double p = static_cast<double>(index) / static_cast<double>(count);

    const double near = static_cast<double>(near_plane);
    const double far = static_cast<double>(far_plane);

    const double linear = near + (far - near) * p;
    const double logarithmic = near * std::pow(far / near, p);

    return static_cast<float>(linear * (1.0 - static_cast<double>(lambda)) + logarithmic * static_cast<double>(lambda));
}

uint32_t cascade_resolution(uint32_t base_resolution, float scale, uint32_t index)
{
    const double scaled =
        static_cast<double>(base_resolution) * std::pow(static_cast<double>(scale), static_cast<double>(index));
    if (scaled <= 1.0)
        return 1;

    return static_cast<uint32_t>(std::min(std::floor(scaled + 0.5), static_cast<double>(base_resolution)));
}

} // namespace

std::vector<ShadowCascade> calculate_shadow_cascades(ShadowCascadeSettings& settings, uint32_t base_resolution,
                                                     float camera_near_plane, float camera_far_plane)
{
    validate_cascade_settings(settings, base_resolution, camera_near_plane, camera_far_plane);

    const uint32_t count = settings.count;
    const float far_plane = std::min(settings.max_shadow_distance, camera_far_plane);

    // N cascades require N + 1 boundary distances
    std::vector<float> boundaries;
    boundaries.reserve(static_cast<size_t>(count) + 1);

    boundaries.push_back(camera_near_plane);

    for (uint32_t i = 1; i < count; ++i)
    {
        const float split = settings.split_mode == CascadeSplitMode::Manual
                                ? settings.manual_splits[i - 1]
                                : practical_split(camera_near_plane, far_plane, i, count, settings.split_lambda);

        if (!std::isfinite(split) || split <= boundaries.back() || split >= far_plane)
            throw std::invalid_argument("Cascade split boundaries are not strictly increasing");

        boundaries.push_back(split);
    }

    boundaries.push_back(far_plane);

    std::vector<ShadowCascade> cascades;
    cascades.reserve(count);

    for (uint32_t i = 0; i < count; ++i)
    {
        ShadowCascade cascade{};

        cascade.resolution = cascade_resolution(base_resolution, settings.resolution_scale, i);

        // Logical cascade boundaries
        cascade.near_distance = boundaries[i];
        cascade.far_distance = boundaries[i + 1];

        // Actual rendering coverage, including blend overlap
        cascade.render_far_distance = cascade.far_distance;
        if (i + 1 < count)
        {
            const float next_far = boundaries[i + 2];
            cascade.render_far_distance += settings.blend_fraction * (next_far - cascade.far_distance);
        }

        cascades.push_back(cascade);
    }

    return cascades;
}

ShadowCascadeProjection calculate_shadow_cascade_projection(const ShadowCascade& cascade, const Matrix4& camera_world,
                                                            const Matrix4& camera_projection,
                                                            const Quaternion& light_rotation,
                                                            float max_occluder_distance)
{
    if (cascade.resolution == 0)
        throw std::invalid_argument("Invalid cascade resolution");

    if (!std::isfinite(max_occluder_distance) || max_occluder_distance < 0.0f)
    {
        throw std::invalid_argument("Invalid maximum occluder distance");
    }

    const Frustum frustum =
        calculate_frustum(camera_world, camera_projection, cascade.near_distance, cascade.render_far_distance);
    const auto& corners = frustum.corners;

    // Bounding sphere of the extended camera-frustum slice to avoid
    // projection scaling caused by camera rotation
    Vector3 center(0.0f);
    for (const Vector3& corner : corners)
        center += corner;
    center /= static_cast<float>(corners.size());

    float radius = 0.0f;
    for (const Vector3& corner : corners)
        radius = std::max(radius, length(corner - center));
    radius = std::max(radius, 0.001f);

    // Determine the projection's stable XY extent
    const float resolution = static_cast<float>(cascade.resolution);
    const float extent = cascade.resolution > 1 ? radius * resolution / (resolution - 1.0f) : radius;
    const float texel_size = (2.0f * extent) / resolution;

    // Convert the frustum center to the light's local orientation
    const Matrix4 inverse_light_rotation = Matrix4(mtx_rotate(inverse(light_rotation)));
    const Vector3 center_light = Vector3(inverse_light_rotation * Vector4(center, 1.0f));

    // Snap the cascade position to the shadow texel grid
    const float snapped_x = std::round(center_light.x / texel_size) * texel_size;
    const float snapped_y = std::round(center_light.y / texel_size) * texel_size;

    // Move the shadow camera backward along its local Z axis
    // so the receiver volume and potential occluders lie in front
    constexpr float depth_margin = 1.0f;
    const float light_offset = radius + max_occluder_distance + depth_margin;

    // Position in the light's rotated coordinate system
    const Vector3 cascade_position_light(snapped_x, snapped_y, center_light.z + light_offset);

    // Convert the snapped position back into world space
    const Vector3 cascade_position = light_rotation * cascade_position_light;

    // Construct the view matrix
    const Matrix4 shadow_world = mtx_translate(cascade_position) * mtx_rotate(light_rotation);
    const Matrix4 view = inverse(shadow_world);

    // Fit the receiver depth range in light space
    float min_z = std::numeric_limits<float>::max();
    float max_z = std::numeric_limits<float>::lowest();
    for (const Vector3& corner : corners)
    {
        const Vector3 light_position = Vector3(view * Vector4(corner, 1.0f));
        min_z = std::min(min_z, light_position.z);
        max_z = std::max(max_z, light_position.z);
    }

    // Right-handed light view:
    // points in front of the light have negative Z
    // Increasing light-space Z moves toward the light
    // Extend the receiver's closest depth toward potential
    // occluders, but retain a positive near plane
    const float near_plane = std::max(0.001f, -max_z - max_occluder_distance);
    const float far_plane = std::max(near_plane + 0.01f, -min_z);

    // Create the orthographic projection
    OrthogonalProjection projection{};
    projection.left = -extent;
    projection.right = extent;
    projection.bottom = -extent;
    projection.top = extent;
    projection.near_plane = near_plane;
    projection.far_plane = far_plane;

    const Matrix4 projection_matrix = orthogonal_projection(projection);

    ShadowCascadeProjection result{};
    result.view_projection = projection_matrix * view;
    result.near_plane = near_plane;
    result.far_plane = far_plane;
    result.half_extent = extent;

    return result;
}

} // namespace omega
