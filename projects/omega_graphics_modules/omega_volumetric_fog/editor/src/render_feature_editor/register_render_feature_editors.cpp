#include <omega_volumetric_fog_editor/icons.hpp>
#include <omega_volumetric_fog_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>

#include <omega_volumetric_fog_editor/render_feature_editor/editors/volumetric_fog_editor.hpp>

#include <omega_volumetric_fog/features/volumetric/volumetric_fog_feature.hpp>

namespace
{

bool apply_fog_configuration(omega::VolumetricFogFeature& fog, const omega::VolumetricFogSettings& settings)
{
    const auto current = fog.settings();
    fog.set_enabled(settings.enabled);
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

void register_volumetric_fog_feature_editor(RenderFeatureEditorRegistry& registry)
{
    registry.register_configurable_feature<omega::VolumetricFogFeature>(
        "Volumetric Fog", edit_volumetric_fog, [](const omega::VolumetricFogFeature& fog) { return fog.settings(); },
        apply_fog_configuration, icons::draw_volumetric_fog);
}

} // namespace omega_editor
