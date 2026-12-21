#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr/component_serializer/serializers/atmosphere_serializer.hpp>

namespace omega
{

void register_atmosphere_component_serializers(ComponentSerializationRegistry& registry)
{
    register_atmosphere_serializer(registry);
}

void register_atmosphere_runtime(ComponentSerializationRegistry& component_serializers, AssetSerializationRegistry&,
                                 GraphicsSystem&)
{
    register_atmosphere_component_serializers(component_serializers);
}

} // namespace omega
