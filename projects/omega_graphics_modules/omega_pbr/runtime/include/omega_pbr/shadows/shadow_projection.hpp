#ifndef OMEGA_SHADOW_PROJECTION_HPP
#define OMEGA_SHADOW_PROJECTION_HPP

#include <shadows/shadow_cascades.hpp>

#include <cstdint>
#include <optional>

namespace omega
{

struct DirectionalCascadeInfo
{
    ShadowCascade cascade;
    ShadowCascadeProjection projection;
};

struct ShadowProjectedView
{
    Matrix4 view_projection{1.0f};
    uint32_t resolution = 0;

    // x = near, y = far, z = projection UV scale
    Vector4 projection_parameters{0.0f};

    std::optional<DirectionalCascadeInfo> cascade_info;
};

struct ShadowProjectionData
{
    std::vector<ShadowProjectedView> views;
};

} // namespace omega

#endif // OMEGA_SHADOW_PROJECTION_HPP
