#ifndef OMEGA_RENDERABLE_HPP
#define OMEGA_RENDERABLE_HPP

#include <omega_graphics/mesh/mesh_handle.hpp>

namespace omega
{

struct Renderable
{
    MeshHandle mesh{};
};

} // namespace omega

#endif // OMEGA_RENDERABLE_HPP
