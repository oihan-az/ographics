#include <omega_pbr_editor/scene_template/register_scene_templates.hpp>

#include <omega_editor/scene_template/scene_template_registry.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr_editor/scene_template/templates/basic_scene_template.hpp>
#include <omega_pbr_editor/scene_template/templates/sponza_scene_template.hpp>

#include <omega_pbr_editor/scene_template/templates/intel_sponza_scene_template.hpp>
#include <omega_pbr_editor/scene_template/templates/bistro_exterior_scene_template.hpp>
#include <omega_pbr_editor/scene_template/templates/bistro_interior_scene_template.hpp>
#include <omega_pbr_editor/scene_template/templates/san_miguel_scene_template.hpp>
namespace omega_editor
{

void register_scene_templates(SceneTemplateRegistry& registry)
{
    const std::string module(omega::PBR_PIPELINE_MODULE_ID);
    const omega::ProjectRuntimeConfig defaults{{module}, std::string(omega::PBR_SCENE_PIPELINE_ID)};

    registry.register_template<BasicSceneTemplate>({.key = "basic",
                                                    .name = "Basic Scene",
                                                    .description = "Atmosphere and sun",
                                                    .icon = SceneTemplateIcon::Atmosphere,
                                                    .default_runtime = defaults});

    registry.register_template<SponzaSceneTemplate>(SponzaSceneTemplate::description(defaults));
    registry.register_template<IntelSponzaSceneTemplate>(IntelSponzaSceneTemplate::description(defaults));
    registry.register_template<BistroExteriorSceneTemplate>(BistroExteriorSceneTemplate::description(defaults));
    registry.register_template<BistroInteriorSceneTemplate>(BistroInteriorSceneTemplate::description(defaults));
    registry.register_template<SanMiguelSceneTemplate>(SanMiguelSceneTemplate::description(defaults));
}

} // namespace omega_editor
