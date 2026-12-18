#include <omega_editor/rendering/preview_scene.hpp>

#include <omega/core/math/angle.hpp>

#include <array>
#include <algorithm>
#include <omega/core/math/vector4.hpp>
#include <cmath>
#include <limits>

namespace omega_editor
{

namespace
{

std::optional<omega::Matrix4> make_preview_normalization(const omega::MeshBounds& bounds)
{
    const auto& minimum = bounds.minimum;
    const auto& maximum = bounds.maximum;

    std::array<double, 3> center{};
    std::array<double, 3> half_extent{};

    for (std::size_t axis = 0; axis < 3; ++axis)
    {
        const double lower = minimum[axis];
        const double upper = maximum[axis];
        if (!std::isfinite(lower) || !std::isfinite(upper) || lower > upper)
            return std::nullopt;

        center[axis] = (lower + upper) * 0.5;
        half_extent[axis] = (upper - lower) * 0.5;
    }

    // Radius of the sphere enclosing the bounding box
    const double radius = std::hypot(half_extent[0], half_extent[1], half_extent[2]);

    if (!std::isfinite(radius) || radius <= 0.0)
        return std::nullopt;

    constexpr double target_radius = 0.95;

    const double scale = target_radius / radius;

    if (!std::isfinite(scale) || scale > std::numeric_limits<float>::max() || static_cast<float>(scale) <= 0.0f)
    {
        return std::nullopt;
    }

    omega::Matrix4 normalization{1.0f};

    for (std::size_t axis = 0; axis < 3; ++axis)
    {
        const double translation = -center[axis] * scale;

        if (!std::isfinite(translation) || std::abs(translation) > std::numeric_limits<float>::max())
        {
            return std::nullopt;
        }

        normalization[axis][axis] = static_cast<float>(scale);

        normalization[3][axis] = static_cast<float>(translation);
    }

    // Three-quarter view
    const float yaw_angle = omega::radians(35.0f);
    const float pitch_angle = omega::radians(20.0f);

    const float cy = std::cos(yaw_angle);
    const float sy = std::sin(yaw_angle);

    const float cx = std::cos(pitch_angle);
    const float sx = std::sin(pitch_angle);

    omega::Matrix4 yaw{1.0f};

    yaw[0][0] = cy;
    yaw[0][2] = -sy;
    yaw[2][0] = sy;
    yaw[2][2] = cy;

    omega::Matrix4 pitch{1.0f};

    pitch[1][1] = cx;
    pitch[1][2] = sx;
    pitch[2][1] = -sx;
    pitch[2][2] = cx;

    return pitch * yaw * normalization;
}

} // namespace

bool extend_preview_bounds(omega::MeshBounds& destination, const omega::MeshBounds& source,
                           const omega::Matrix4& transform)
{
    // Transform every corner of the local-space AABB
    for (unsigned corner = 0; corner < 8; ++corner)
    {
        const omega::Vector4 position{corner & 1 ? source.maximum[0] : source.minimum[0],

                                      corner & 2 ? source.maximum[1] : source.minimum[1],

                                      corner & 4 ? source.maximum[2] : source.minimum[2],

                                      1.0f};

        const auto transformed = transform * position;

        for (size_t axis = 0; axis < 3; ++axis)
        {
            const float value = transformed[axis];

            if (!std::isfinite(value))
                return false;

            destination.minimum[axis] = std::min(destination.minimum[axis], value);

            destination.maximum[axis] = std::max(destination.maximum[axis], value);
        }
    }

    return true;
}

bool normalize_preview_scene(PreviewScene& scene, const omega::MeshBounds& bounds)
{
    const auto normalization = make_preview_normalization(bounds);
    if (!normalization || scene.items.empty())
        return false;

    for (auto& item : scene.items)
        item.model = *normalization * item.model;

    return true;
}

} // namespace omega_editor
