#ifndef OMEGA_RENDER_VIEW_POSE_HPP
#define OMEGA_RENDER_VIEW_POSE_HPP

#include <omega/core/math/vector3.hpp>

namespace omega
{

struct RenderViewPose
{
    Vector3 position{0.0f};
    Vector3 forward{0.0f, 0.0f, -1.0f};
};

} // namespace omega

#endif // OMEGA_RENDER_VIEW_POSE_HPP
