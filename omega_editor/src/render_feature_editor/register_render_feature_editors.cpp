#include <omega_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>

#include <omega_editor/render_feature_editor/editors/shadow_map_gen_editor.hpp>
#include <omega_editor/render_feature_editor/editors/volumetric_fog_editor.hpp>

#include <omega/graphics/pipelines/raster_pipeline/features/shadow_map_gen.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/volumetric_fog_feature.hpp>

namespace omega_editor
{

void register_render_feature_editors(RenderFeatureEditorRegistry& registry, omega::ComponentSystem& components)
{
    registry.register_feature<omega::ShadowMapGen>
    (
        "Shadow Map Generation",
        [&components](omega::ShadowMapGen& shadows)
        {
            edit_shadow_map_gen(shadows, components);
        }, 
        icons::draw_shadow_map_generation
    );

    registry.register_feature<omega::VolumetricFogFeature>
    (
        "Volumetric Fog",
        [](omega::VolumetricFogFeature& fog)
        {
            edit_volumetric_fog(fog);
        }, 
        icons::draw_volumetric_fog
    );
}

} // namespace omega_editor