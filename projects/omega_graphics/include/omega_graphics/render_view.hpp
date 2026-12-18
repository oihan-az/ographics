#ifndef OMEGA_RENDER_VIEW_HPP
#define OMEGA_RENDER_VIEW_HPP

#include <omega/core/math/matrix4.hpp>

namespace omega
{

struct RenderView
{
    Matrix4 view_projection{1.0f};
};

} // namespace omega

#endif // OMEGA_RENDER_VIEW_HPP
