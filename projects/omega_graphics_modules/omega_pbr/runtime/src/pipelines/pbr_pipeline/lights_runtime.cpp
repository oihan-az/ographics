#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr/component_serializer/serializers/directional_light_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/point_light_serializer.hpp>
#include <omega_pbr/component_serializer/serializers/spot_light_serializer.hpp>

namespace omega
{

void register_lights_component_serializers(ComponentSerializationRegistry& registry)
{
    register_directional_light_serializer(registry);
    register_point_light_serializer(registry);
    register_spot_light_serializer(registry);
}

void register_lights_runtime(ComponentSerializationRegistry& component_serializers, AssetSerializationRegistry&,
                             GraphicsSystem&)
{
    register_lights_component_serializers(component_serializers);
}

} // namespace omega
