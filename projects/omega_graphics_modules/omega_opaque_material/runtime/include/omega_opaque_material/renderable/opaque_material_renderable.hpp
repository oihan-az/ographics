#ifndef OMEGA_OPAQUE_MATERIAL_RENDERABLE_HPP
#define OMEGA_OPAQUE_MATERIAL_RENDERABLE_HPP

#include <omega_ecs/component/component_traits.hpp>
#include <omega_graphics/renderable/material_renderable.hpp>
#include <omega_opaque_material/renderable/opaque_renderable.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_scene/transform/transform.hpp>

namespace omega
{

template <typename T> struct OpaqueMaterialRenderable : public MaterialRenderable<T, OpaqueRenderable>
{
    MaterialHandle<OpaqueMaterial> opaque_material(const GraphicsAssetSystem& materials) const override
    {
        const T* material = materials.get(this->material);
        if (!material)
            return {};

        return material->opaque_material;
    }
};

template <typename T> struct ComponentTraits<OpaqueMaterialRenderable<T>>
{
    using Dependencies = TypeList<Transform>;
};

template <typename T> struct ComponentBases<OpaqueMaterialRenderable<T>>
{
    using Types = TypeList<OpaqueRenderable, Renderable>;
};

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_RENDERABLE_HPP
