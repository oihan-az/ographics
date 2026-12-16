#ifndef OMEGA_FRUSTUM_HPP
#define OMEGA_FRUSTUM_HPP

#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector3.hpp>

#include <array>

namespace omega
{

struct Frustum
{
    // Near plane: 0..3
    // Far plane:  4..7
    //
    // Within each plane:
    // 0: bottom-left
    // 1: bottom-right
    // 2: top-right
    // 3: top-left
    std::array<Vector3, 8> corners{};
};

Frustum calculate_frustum(const Matrix4& camera_world, const Matrix4& camera_view_projection, float near_distance,
                          float far_distance);

} // namespace omega

#endif // OMEGA_FRUSTUM_HPP
