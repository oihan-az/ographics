#ifndef OMEGA_PBR_RUNTIME_MODULE_HPP
#define OMEGA_PBR_RUNTIME_MODULE_HPP

#include <string_view>
#include <omega_lights/runtime.hpp>
#include <omega_shadows/runtime.hpp>
#include <omega_atmosphere/runtime.hpp>
#include <omega_volumetric_fog/runtime.hpp>
#include <omega_tone_mapping/runtime.hpp>
#include <omega_pbr_surface/runtime.hpp>

namespace omega
{

class AssetSerializationRegistry;
class ComponentSerializationRegistry;
class GraphicsSystem;

inline constexpr std::string_view PBR_PIPELINE_MODULE_ID = "omega.pbr_pipeline";

void register_pbr_runtime(ComponentSerializationRegistry& component_serializers,
                          AssetSerializationRegistry& asset_serializers, GraphicsSystem& graphics);
void register_pbr_pipeline_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_pbr_component_serializers(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_PBR_RUNTIME_MODULE_HPP
