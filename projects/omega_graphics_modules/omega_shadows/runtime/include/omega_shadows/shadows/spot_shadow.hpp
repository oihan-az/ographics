#ifndef OMEGA_SPOT_SHADOW_HPP
#define OMEGA_SPOT_SHADOW_HPP

#include <omega_ecs/component/component_traits.hpp>
#include <omega_lights/lighting/spot_light.hpp>
#include <omega_shadows/shadows/shadow_map.hpp>
#include <omega_shadows/shadows/shadow_compare.hpp>
#include <omega_shadows/shadows/shadow_filter.hpp>

#include <cstdint>

namespace omega
{

struct SpotShadow
{
    ShadowMapSettings map{1024};
    ShadowCompare compare{};
    ShadowFilter filter{};
    float near_plane = 0.1f;
};

template <> struct ComponentTraits<SpotShadow>
{
    using Dependencies = TypeList<SpotLight>;
};

} // namespace omega

#endif // OMEGA_SPOT_SHADOW_HPP
