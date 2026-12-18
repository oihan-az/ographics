#ifndef OMEGA_MESH_PRIMITIVES_HPP
#define OMEGA_MESH_PRIMITIVES_HPP

#include <omega_graphics/mesh/mesh_asset.hpp>

#include <cstdint>

namespace omega
{

MeshAsset create_sphere_mesh(float radius = 1.0f, uint32_t slices = 64, uint32_t stacks = 32);

} // namespace omega

#endif // OMEGA_MESH_PRIMITIVES_HPP
