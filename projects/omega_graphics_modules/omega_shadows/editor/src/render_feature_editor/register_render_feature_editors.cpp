#include <omega_shadows_editor/icons.hpp>
#include <omega_shadows_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>

#include <omega_shadows_editor/render_feature_editor/editors/shadow_map_gen_editor.hpp>

#include <omega_shadows/features/shadows/shadow_map_gen.hpp>

namespace
{

struct ShadowConfiguration
{
    omega::ShadowLodSettings lod;
    uint32_t page_budget;
    omega::ShadowAtlasSettings atlas;

    static ShadowConfiguration defaults(const omega::ShadowMapGen&)
    {
        return {omega::ShadowLodSettings{}, omega::ShadowAtlasSettings{}.max_atlases, {}};
    }
};

bool apply_shadow_configuration(omega::ShadowMapGen& shadows, const ShadowConfiguration& settings)
{
    if (!shadows.set_atlas_configuration(settings.atlas, settings.page_budget))
        return false;

    shadows.set_lod_settings(settings.lod);
    return true;
}

} // namespace

namespace omega_editor
{

void register_shadow_feature_editor(RenderFeatureEditorRegistry& registry, omega::ComponentSystem& components)
{
    registry.register_configurable_feature<omega::ShadowMapGen>(
        "Shadow Map Generation",
        [&components](omega::ShadowMapGen& shadows) { return edit_shadow_map_gen(shadows, components); },
        [](const omega::ShadowMapGen& shadows)
        {
            return ShadowConfiguration{shadows.lod_settings(), shadows.requested_page_budget(),
                                       shadows.requested_atlas_settings()};
        },
        apply_shadow_configuration, icons::draw_shadow_map_generation);
}

} // namespace omega_editor
