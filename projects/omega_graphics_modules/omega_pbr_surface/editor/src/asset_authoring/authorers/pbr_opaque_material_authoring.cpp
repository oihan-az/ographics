#include <omega_pbr_surface_editor/asset_authoring/authorers/pbr_opaque_material_authoring.hpp>
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_pbr_surface/material/materials/pbr_opaque_material.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>

#include <utility>

namespace omega_editor
{

void register_pbr_opaque_material_authoring(AssetAuthoringRegistry& registry, omega::GraphicsAssetSystem& assets)
{
    using Handle = omega::MaterialHandle<omega::PbrOpaqueMaterial>;
    using BaseHandle = omega::MaterialHandle<omega::OpaqueMaterial>;
    registry.register_type<Handle>(
        "PBR Material",
        {.create =
             [&assets](AssetAuthoringContext& context)
         {
             const auto name = context.unique_name("New PBR Material");
             const auto base = context.create<BaseHandle>(
                 name + " Base",
                 [&assets](std::string unique)
                 {
                     return assets.create(omega::OpaqueMaterial{},
                                          {std::move(unique), omega::ResidencyPolicy::OnDemand});
                 });

             return context.create<Handle>(name,
                                           [&assets, base](std::string unique)
                                           {
                                               omega::PbrOpaqueMaterial value{};
                                               value.opaque_material = base;
                                               value.metallic_factor = 0.0f;
                                               value.roughness_factor = 0.5f;
                                               return assets.create(
                                                   value, {std::move(unique), omega::ResidencyPolicy::OnDemand});
                                           });
         },
         // Keep the existing shallow-copy semantics: referenced assets are shared
         .duplicate =
             [&assets](AssetAuthoringContext& context, Handle source, std::string name)
         {
             return context.create<Handle>(
                 std::move(name), [&assets, source](std::string unique)
                 { return assets.duplicate(source, {std::move(unique), omega::ResidencyPolicy::OnDemand}); });
         }});
}

} // namespace omega_editor
