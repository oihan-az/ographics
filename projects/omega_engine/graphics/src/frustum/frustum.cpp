#include <omega_graphics/frustum/frustum.hpp>

#include <omega/core/math/vector2.hpp>
#include <omega/core/math/vector4.hpp>

#include <array>
#include <cmath>
#include <stdexcept>

namespace omega
{

Frustum calculate_frustum(const Matrix4& camera_world, const Matrix4& camera_projection, float near_distance,
                          float far_distance)
{
    if (!std::isfinite(near_distance) || !std::isfinite(far_distance) || near_distance <= 0.0f ||
        far_distance <= near_distance)
    {
        throw std::invalid_argument("Invalid frustum depth range");
    }

    const auto ndc_depth = [&](float distance)
    {
        const Vector4 clip = camera_projection * Vector4(0.0f, 0.0f, -distance, 1.0f);
        return clip.z / clip.w;
    };

    const float near_depth = ndc_depth(near_distance);
    const float far_depth = ndc_depth(far_distance);

    constexpr std::array<Vector2, 4> xy = {{{-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}}};

    const Matrix4 inverse_projection = inverse(camera_projection);

    Frustum frustum{};
    for (uint32_t i = 0; i < 4; ++i)
    {
        const auto unproject = [&](float depth)
        {
            const Vector4 clip(xy[i].x, xy[i].y, depth, 1.0f);

            Vector4 view = inverse_projection * clip;
            view /= view.w;

            return Vector3(camera_world * view);
        };

        frustum.corners[i] = unproject(near_depth);
        frustum.corners[i + 4] = unproject(far_depth);
    }

    return frustum;
}

} // namespace omega
