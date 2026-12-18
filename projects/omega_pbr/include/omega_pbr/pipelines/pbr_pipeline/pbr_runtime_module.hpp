#ifndef OMEGA_PBR_RUNTIME_MODULE_HPP
#define OMEGA_PBR_RUNTIME_MODULE_HPP

#include <string_view>

namespace omega
{

class AssetSerializationRegistry;
class ComponentSerializationRegistry;
class GraphicsSystem;

inline constexpr std::string_view PBR_RUNTIME_MODULE_ID = "omega.pbr";

void register_pbr_runtime(ComponentSerializationRegistry& component_serializers,
                          AssetSerializationRegistry& asset_serializers, GraphicsSystem& graphics);
void register_pbr_component_serializers(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_PBR_RUNTIME_MODULE_HPP
