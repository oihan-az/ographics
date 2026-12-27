#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_ibl/ibl/ibl.hpp>
#include <omega_opaque_material/runtime.hpp>

namespace omega
{

void register_pbr_runtime(ComponentSerializationRegistry& component_serializers,
                          AssetSerializationRegistry& asset_serializers, GraphicsSystem& graphics)
{
    register_lights_component_serializers(component_serializers);
    register_shadows_component_serializers(component_serializers);
    register_atmosphere_runtime(component_serializers, asset_serializers, graphics);
    register_ibl_runtime(component_serializers, asset_serializers, graphics);
    register_opaque_material_runtime(component_serializers, asset_serializers, graphics);
    register_pbr_surface_runtime(component_serializers, asset_serializers, graphics);
    register_pbr_pipeline_runtime(component_serializers, asset_serializers, graphics);
}

} // namespace omega
