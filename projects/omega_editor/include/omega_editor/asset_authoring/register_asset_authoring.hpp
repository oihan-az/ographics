#pragma once
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>

namespace omega_editor
{
inline void register_asset_authoring(AssetAuthoringRegistry& registry, omega::Engine& engine)
{
    registry.register_material<omega::OpaqueMaterial>(
        "Opaque Material",
        [&registry, &engine]
        {
            auto& assets = engine.graphics().assets();
            const auto handle = assets.create(omega::OpaqueMaterial{},
                                              {registry.unique_name("New Material"), omega::ResidencyPolicy::OnDemand});
            const auto id = omega::AssetId::from(handle);
            try
            {
                engine.project_assets().register_assets(std::span{&id, 1});
            }
            catch (...)
            {
                assets.destroy(handle);
                throw;
            }
            return id;
        });
    registry.register_material<omega::PbrOpaqueMaterial>(
        "PBR Material",
        [&registry, &engine]
        {
            auto& assets = engine.graphics().assets();
            const auto name = registry.unique_name("New PBR Material");
            const auto base = assets.create(omega::OpaqueMaterial{},
                                            {registry.unique_name(name + " Base"), omega::ResidencyPolicy::OnDemand});
            omega::MaterialHandle<omega::PbrOpaqueMaterial> handle;
            try
            {
                omega::PbrOpaqueMaterial value{};
                value.opaque_material = base;
                value.metallic_factor = 0.0f;
                value.roughness_factor = 0.5f;
                handle = assets.create(value, {name, omega::ResidencyPolicy::OnDemand});
                const std::array ids{omega::AssetId::from(base), omega::AssetId::from(handle)};
                engine.project_assets().register_assets(ids);
                return ids.back();
            }
            catch (...)
            {
                if (handle.is_valid())
                    assets.destroy(handle);
                assets.destroy(base);
                throw;
            }
        });
}
} // namespace omega_editor
