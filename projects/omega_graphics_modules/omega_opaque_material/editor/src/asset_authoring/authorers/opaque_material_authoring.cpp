#include <omega_opaque_material_editor/asset_authoring/authorers/opaque_material_authoring.hpp>
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>

#include <utility>

namespace omega_editor
{

void register_opaque_material_authoring(AssetAuthoringRegistry& registry, omega::GraphicsAssetSystem& assets)
{
    using Handle = omega::MaterialHandle<omega::OpaqueMaterial>;
    registry.register_type<Handle>(
        "Opaque Material",
        {.create =
             [&assets](AssetAuthoringContext& context)
         {
             return context.create<Handle>(
                 "New Material",
                 [&assets](std::string name)
                 {
                     return assets.create(omega::OpaqueMaterial{}, {std::move(name), omega::ResidencyPolicy::OnDemand});
                 });
         },
         .duplicate =
             [&assets](AssetAuthoringContext& context, Handle source, std::string name)
         {
             return context.create<Handle>(
                 std::move(name), [&assets, source](std::string unique)
                 { return assets.duplicate(source, {std::move(unique), omega::ResidencyPolicy::OnDemand}); });
         }});
}

} // namespace omega_editor
