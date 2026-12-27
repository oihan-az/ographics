#include <omega_shadows/shadows/shadow_lod.hpp>

#include <omega/core/math/vector4.hpp>
#include <omega/core/math/constants.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <limits>

namespace omega
{
namespace
{

float full_screen_extent(const ShadowLodCamera& camera)
{
    return static_cast<float>(std::max(camera.width, camera.height));
}

template <size_t point_count>
float projected_extent(const ShadowLodCamera& camera, const std::array<Vector3, point_count>& view_points)
{
    const float full_extent = full_screen_extent(camera);

    float min_x = std::numeric_limits<float>::max();
    float min_y = std::numeric_limits<float>::max();
    float max_x = std::numeric_limits<float>::lowest();
    float max_y = std::numeric_limits<float>::lowest();

    bool has_projected_points = false;

    const float near_plane = camera.near_plane;
    const float far_plane = camera.far_plane;
    if (!std::isfinite(near_plane) || !std::isfinite(far_plane) || near_plane >= far_plane)
        return full_extent;

    // Project a point already clipped against the camera depth range
    const auto project = [&](const Vector3& point) -> bool
    {
        const Vector4 clip = camera.projection * Vector4(point, 1.0f);
        if (clip.w <= 0.0f || !std::isfinite(clip.w))
            return false;

        const float x = clip.x / clip.w;
        const float y = clip.y / clip.w;
        if (!std::isfinite(x) || !std::isfinite(y))
            return false;

        min_x = std::min(min_x, x);
        min_y = std::min(min_y, y);
        max_x = std::max(max_x, x);
        max_y = std::max(max_y, y);

        has_projected_points = true;
        return true;
    };

    // Project original vertices within the camera depth range
    for (const Vector3& point : view_points)
    {
        if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z))
            return full_extent;

        const float depth = -point.z;
        if (depth < near_plane || depth > far_plane)
            continue;

        if (!project(point))
            return full_extent;
    }

    // Clip segments against both camera depth planes
    // Assume convex volumes, so any segment between their vertices remains inside the bounding volume
    // By checking every pair, we include all actual edges and some harmless internal diagonals
    const std::array<float, 2> planes = {near_plane, far_plane};
    for (size_t i = 0; i < point_count; ++i)
    {
        const Vector3& a = view_points[i];
        const float depth_a = -a.z;

        for (size_t j = i + 1; j < point_count; ++j)
        {
            const Vector3& b = view_points[j];
            const float depth_b = -b.z;

            for (float plane : planes)
            {
                const bool intersects = (depth_a < plane && depth_b > plane) || (depth_a > plane && depth_b < plane);
                if (!intersects)
                    continue;

                const float t = (plane - depth_a) / (depth_b - depth_a);

                const Vector3 intersection = a + (b - a) * t;
                if (!project(intersection))
                    return full_extent;
            }
        }
    }

    // The entire volume is outside the camera depth range
    if (!has_projected_points)
        return 0.0f;

    // Completely outside the viewport
    if (max_x <= -1.0f || min_x >= 1.0f || max_y <= -1.0f || min_y >= 1.0f)
    {
        return 0.0f;
    }

    // Intersect projected bounds with the viewport
    min_x = std::clamp(min_x, -1.0f, 1.0f);
    max_x = std::clamp(max_x, -1.0f, 1.0f);
    min_y = std::clamp(min_y, -1.0f, 1.0f);
    max_y = std::clamp(max_y, -1.0f, 1.0f);

    const float width = (max_x - min_x) * 0.5f * camera.width;
    const float height = (max_y - min_y) * 0.5f * camera.height;
    if (width <= 0.0f || height <= 0.0f)
        return 0.0f;

    // Return the side length of a square with the same area as the projected bounding rectangle
    const float area = width * height;
    return std::sqrt(area);
}

} // namespace

float projected_point_light_extent(const ShadowLodCamera& camera, const Vector3& position, float range)
{
    if (range <= 0.0f)
        return 0.0f;

    // Bounding box
    const Vector3 center = Vector3(camera.view * Vector4(position, 1.0f));
    std::array<Vector3, 8> points{};
    for (uint32_t i = 0; i < points.size(); ++i)
    {
        points[i] = center + Vector3((i & 1u) ? range : -range, (i & 2u) ? range : -range, (i & 4u) ? range : -range);
    }

    return projected_extent(camera, points);
}

float projected_spot_light_extent(const ShadowLodCamera& camera, const Matrix4& light_world, float range,
                                  float outer_angle)
{
    if (range <= 0.0f)
        return 0.0f;

    const float half_angle = outer_angle * 0.5f;
    if (half_angle <= 0.0f || half_angle >= half_pi<float>())
        return full_screen_extent(camera);

    const float radius = range * std::tan(half_angle);

    // Bounding pyramid
    // A square encloses the circular cone base
    std::array<Vector3, 5> points{Vector3(0.0f, 0.0f, 0.0f), Vector3(-radius, -radius, -range),
                                  Vector3(radius, -radius, -range), Vector3(radius, radius, -range),
                                  Vector3(-radius, radius, -range)};

    const Matrix4 light_to_view = camera.view * light_world;
    for (Vector3& point : points)
    {
        point = Vector3(light_to_view * Vector4(point, 1.0f));
    }

    return projected_extent(camera, points);
}

uint32_t update_shadow_lod(ShadowLodState& state, const ShadowLodSettings& settings, float projected_extent,
                           uint32_t min_resolution, uint32_t max_resolution)
{
    state.projected_extent = projected_extent;

    const auto commit = [&](uint32_t resolution)
    {
        state.initialized = true;
        state.desired_resolution = resolution;

        state.downgrade_candidate = 0;
        state.downgrade_frames = 0;
        state.cull_frames = 0;

        return resolution;
    };

    // Fixed-resolution mode
    if (!settings.enabled)
        return commit(max_resolution);

    const float raw_demand = projected_extent * std::max(0.0f, settings.resolution_scale);
    const float demand = std::isfinite(raw_demand) ? std::clamp(raw_demand, 0.0f, static_cast<float>(max_resolution))
                                                   : static_cast<float>(max_resolution);

    const uint32_t target =
        std::clamp(std::bit_ceil(static_cast<uint32_t>(std::ceil(demand))), min_resolution, max_resolution);
    const uint32_t current = state.desired_resolution;

    // Shadow culling
    if (settings.culling_enabled)
    {
        const float cull_threshold = std::max(0.0f, settings.cull_threshold);
        const float restore_threshold = std::max(cull_threshold, settings.restore_threshold);
        const bool below_threshold = projected_extent <= cull_threshold;

        // Initial evaluation
        if (!state.initialized)
        {
            return commit(below_threshold ? 0u : target);
        }

        // Currently culled: wait until the light is
        // sufficiently visible before restoring its shadows
        if (current == 0)
        {
            if (below_threshold || projected_extent < restore_threshold)
                return 0;

            return commit(target);
        }

        // Currently active: evaluate shadow removal
        if (below_threshold)
        {
            state.downgrade_candidate = 0;
            state.downgrade_frames = 0;

            ++state.cull_frames;
            if (state.cull_frames >= settings.cull_delay_frames)
                return commit(0);

            state.desired_resolution = std::clamp(current, min_resolution, max_resolution);
            return state.desired_resolution;
        }

        // The light became sufficiently visible again
        // before the culling delay elapsed
        state.cull_frames = 0;
    }
    else
    {
        state.cull_frames = 0;
    }

    // Initial allocation, restoration when culling is disabled,
    // or a change to the permitted resolution range
    if (!state.initialized || current == 0 || current < min_resolution || current > max_resolution)
    {
        return commit(target);
    }

    // Upgrade
    if (target > current)
    {
        state.downgrade_candidate = 0;
        state.downgrade_frames = 0;

        const float threshold = current * std::max(1.0f, settings.upgrade_threshold);
        if (demand >= threshold)
            return commit(target);
    }
    // Downgrade
    else if (target < current)
    {
        const float threshold = (current * 0.5f) * std::clamp(settings.downgrade_threshold, 0.0f, 1.0f);
        if (demand <= threshold)
        {
            if (state.downgrade_candidate != target)
            {
                state.downgrade_candidate = target;
                state.downgrade_frames = 0;
            }

            ++state.downgrade_frames;
            if (state.downgrade_frames >= settings.downgrade_delay_frames)
                return commit(target);

            return current;
        }

        state.downgrade_candidate = 0;
        state.downgrade_frames = 0;
    }
    else
    {
        state.downgrade_candidate = 0;
        state.downgrade_frames = 0;
    }

    return current;
}

} // namespace omega
