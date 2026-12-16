#ifndef OMEGA_OPAQUE_RENDERABLE_HPP
#define OMEGA_OPAQUE_RENDERABLE_HPP

#include <omega/material/material_handle.hpp>
#include <omega/material/materials/opaque_material.hpp>
#include <omega/renderable/renderable.hpp>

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
