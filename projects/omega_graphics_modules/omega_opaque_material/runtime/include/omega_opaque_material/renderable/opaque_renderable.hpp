#ifndef OMEGA_OPAQUE_RENDERABLE_HPP
#define OMEGA_OPAQUE_RENDERABLE_HPP

#include <omega_graphics/material/material_handle.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>
#include <omega_graphics/renderable/renderable.hpp>

namespace omega
{

class GraphicsAssetSystem;

struct OpaqueRenderable : public Renderable
{
    virtual ~OpaqueRenderable() = default;

    virtual MaterialHandle<OpaqueMaterial> opaque_material(const GraphicsAssetSystem& materials) const = 0;
};

} // namespace omega

#endif // OMEGA_OPAQUE_RENDERABLE_HPP
