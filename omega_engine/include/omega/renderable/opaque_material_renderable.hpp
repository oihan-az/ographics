#ifndef OMEGA_OPAQUE_MATERIAL_RENDERABLE_HPP
#define OMEGA_OPAQUE_MATERIAL_RENDERABLE_HPP

#include <omega/core/component/component_traits.hpp>
#include <omega/renderable/material_renderable.hpp>
#include <omega/renderable/opaque_renderable.hpp>
#include <omega/material/material_system.hpp>
#include <omega/transform/transform.hpp>

namespace omega
{

template <typename T>
struct OpaqueMaterialRenderable : public MaterialRenderable<T, OpaqueRenderable>
{
    std::optional<AlphaMaskProperties> alpha_mask_properties(
        MaterialSystem& materials) const override
    {
        const T* material = materials.get(this->material);
        if (!material)
            return std::nullopt;

        AlphaMaskProperties properties{};
        properties.enabled = material->alpha_mask;
        properties.cutoff = material->alpha_cutoff;
        properties.factor = material->base_color_factor.a;
        properties.texture = material->base_color_texture;

        return properties;
    }
};

template <typename T>
struct ComponentTraits<OpaqueMaterialRenderable<T>>
{
    using Dependencies = TypeList<Transform>;
};

template <typename T>
struct ComponentBases<OpaqueMaterialRenderable<T>>
{
    using Types = TypeList<OpaqueRenderable, Renderable>;
};

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_RENDERABLE_HPP