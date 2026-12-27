#ifndef OMEGA_SHADOW_CASTER_HPP
#define OMEGA_SHADOW_CASTER_HPP

#include <omega_ecs/component/component_traits.hpp>
#include <omega_opaque_material/renderable/opaque_renderable.hpp>

namespace omega
{

struct ShadowCaster
{
};

template <> struct ComponentTraits<ShadowCaster>
{
    using Dependencies = TypeList<AnyDerived<OpaqueRenderable>>;
};

} // namespace omega

#endif // OMEGA_SHADOW_CASTER_HPP
