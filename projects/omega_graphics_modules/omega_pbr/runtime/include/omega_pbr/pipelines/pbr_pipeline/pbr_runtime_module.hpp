#ifndef OMEGA_PBR_RUNTIME_MODULE_HPP
#define OMEGA_PBR_RUNTIME_MODULE_HPP

#include <string_view>

namespace omega
{

class AssetSerializationRegistry;
class ComponentSerializationRegistry;
class GraphicsSystem;

inline constexpr std::string_view PBR_PIPELINE_MODULE_ID = "omega.pbr_pipeline";

void register_pbr_runtime(ComponentSerializationRegistry& component_serializers,
                          AssetSerializationRegistry& asset_serializers, GraphicsSystem& graphics);
void register_pbr_surface_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_pbr_pipeline_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_lights_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_shadows_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_atmosphere_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_tone_mapping_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_volumetric_fog_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_lights_component_serializers(ComponentSerializationRegistry& registry);
void register_shadows_component_serializers(ComponentSerializationRegistry& registry);
void register_atmosphere_component_serializers(ComponentSerializationRegistry& registry);
void register_pbr_surface_component_serializers(ComponentSerializationRegistry& registry);
void register_pbr_component_serializers(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_PBR_RUNTIME_MODULE_HPP
