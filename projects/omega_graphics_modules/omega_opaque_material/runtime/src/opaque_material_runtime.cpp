#include <omega_opaque_material/runtime.hpp>
#include <omega_opaque_material/asset_serializer/serializers/opaque_material_asset_persistence.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_serialization/asset/asset_serialization_registry.hpp>

namespace omega
{
void register_opaque_material_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry& asset_serializers,
                                      GraphicsSystem& graphics)
{
    auto& assets = graphics.assets();
    asset_serializers.register_serializer<MaterialHandle<OpaqueMaterial>>(
        "opaque_material", make_opaque_material_asset_persistence(assets));
}
} // namespace omega
