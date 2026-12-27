#include <omega_pbr_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>

#include <omega_pbr_editor/render_feature_editor/editors/shadow_map_gen_editor.hpp>
#include <omega_pbr_editor/render_feature_editor/editors/volumetric_fog_editor.hpp>

#include <omega_pbr/features/shadows/shadow_map_gen.hpp>
#include <omega_pbr/features/volumetric/volumetric_fog_feature.hpp>

namespace
{

struct ShadowConfiguration
{
    omega::ShadowLodSettings lod;
    uint32_t page_budget;

    static ShadowConfiguration defaults(const omega::ShadowMapGen& shadows)
    {
        return {omega::ShadowLodSettings{}, shadows.atlas_settings().max_atlases};
    }
};

bool apply_shadow_configuration(omega::ShadowMapGen& shadows, const ShadowConfiguration& settings)
{
    if (shadows.page_budget() != settings.page_budget && !shadows.set_page_budget(settings.page_budget))
        return false;

    shadows.set_lod_settings(settings.lod);
    return true;
}

bool apply_fog_configuration(omega::VolumetricFogFeature& fog, const omega::VolumetricFogSettings& settings)
{
    const auto current = fog.settings();
    if (current.grid != settings.grid)
        fog.set_froxel_grid(settings.grid);
    if (current.medium != settings.medium)
        fog.set_medium(settings.medium);
    if (current.lighting != settings.lighting)
        fog.set_lighting(settings.lighting);
    if (current.sampling != settings.sampling)
        fog.set_sampling(settings.sampling);
    if (current.temporal != settings.temporal)
        fog.set_temporal(settings.temporal);
    if (current.spatial_filter != settings.spatial_filter)
        fog.set_spatial_filter(settings.spatial_filter);
    return true;
}

} // namespace

namespace omega_editor
{

void register_shadow_feature_editor(RenderFeatureEditorRegistry& registry, omega::ComponentSystem& components)
{
    registry.register_configurable_feature<omega::ShadowMapGen>(
        "Shadow Map Generation", [&components](omega::ShadowMapGen& shadows)
        { return edit_shadow_map_gen(shadows, components); }, [](const omega::ShadowMapGen& shadows)
        { return ShadowConfiguration{shadows.lod_settings(), shadows.page_budget()}; }, apply_shadow_configuration,
        icons::draw_shadow_map_generation);
}

void register_volumetric_fog_feature_editor(RenderFeatureEditorRegistry& registry)
{
    registry.register_configurable_feature<omega::VolumetricFogFeature>(
        "Volumetric Fog", edit_volumetric_fog, [](const omega::VolumetricFogFeature& fog) { return fog.settings(); },
        apply_fog_configuration, icons::draw_volumetric_fog);
}

} // namespace omega_editor
