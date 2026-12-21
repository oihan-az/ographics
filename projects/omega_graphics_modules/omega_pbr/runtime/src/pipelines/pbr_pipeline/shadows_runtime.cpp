#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr/component_serializer/serializers/shadow_caster_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/directional_shadow_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/point_shadow_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/spot_shadow_serializer.hpp>

namespace omega
{

void register_shadows_component_serializers(ComponentSerializationRegistry& registry)
{
    register_shadow_caster_serializer(registry);
    register_directional_shadow_serializer(registry);
    register_point_shadow_serializer(registry);
    register_spot_shadow_serializer(registry);
}

void register_shadows_runtime(ComponentSerializationRegistry& component_serializers, AssetSerializationRegistry&,
                              GraphicsSystem&)
{
    register_shadows_component_serializers(component_serializers);
}

} // namespace omega
