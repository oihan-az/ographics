#ifndef OMEGA_PBR_OPAQUE_RENDERABLE_HPP
#define OMEGA_PBR_OPAQUE_RENDERABLE_HPP

#include <omega_pbr/material/materials/pbr_opaque_material.hpp>
#include <omega_pbr/renderable/opaque_material_renderable.hpp>

namespace omega
{

using PbrOpaqueRenderable = OpaqueMaterialRenderable<PbrOpaqueMaterial>;

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_RENDERABLE_HPP
