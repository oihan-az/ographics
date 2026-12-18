#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>

#include <omega_pbr/component_serializer/serializers/pbr_opaque_renderable_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/shadow_caster_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/directional_light_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/point_light_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/spot_light_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/atmosphere_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/directional_shadow_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/point_shadow_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/spot_shadow_serializer.hpp>

namespace omega
{

void register_pbr_component_serializers(ComponentSerializationRegistry& registry)
{
    register_pbr_opaque_renderable_serializer(registry);
    register_shadow_caster_serializer(registry);
    register_directional_light_serializer(registry);
    register_point_light_serializer(registry);
    register_spot_light_serializer(registry);
    register_atmosphere_serializer(registry);
    register_directional_shadow_serializer(registry);
    register_point_shadow_serializer(registry);
    register_spot_shadow_serializer(registry);
}

} // namespace omega
