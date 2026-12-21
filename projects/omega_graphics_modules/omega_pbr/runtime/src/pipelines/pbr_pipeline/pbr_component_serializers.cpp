#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>

namespace omega
{

void register_pbr_component_serializers(ComponentSerializationRegistry& registry)
{
    register_lights_component_serializers(registry);
    register_shadows_component_serializers(registry);
    register_atmosphere_component_serializers(registry);
    register_pbr_surface_component_serializers(registry);
}

} // namespace omega
