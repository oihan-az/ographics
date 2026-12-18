#ifndef OMEGA_DIRECTIONAL_SHADOW_HPP
#define OMEGA_DIRECTIONAL_SHADOW_HPP

#include <omega_ecs/component/component_traits.hpp>
#include <omega_pbr/lighting/directional_light.hpp>
#include <omega_pbr/shadows/shadow_map.hpp>
#include <omega_pbr/shadows/shadow_compare.hpp>
#include <omega_pbr/shadows/shadow_filter.hpp>
#include <omega_pbr/shadows/shadow_cascades.hpp>

#include <cstdint>

namespace omega
{

struct DirectionalShadow
{
    ShadowMapSettings map{2048};
    ShadowCompare compare{};
    ShadowFilter filter{};
    ShadowCascadeSettings cascades{};
};

template <> struct ComponentTraits<DirectionalShadow>
{
    using Dependencies = TypeList<DirectionalLight>;
};

} // namespace omega

#endif // OMEGA_DIRECTIONAL_SHADOW_HPP
