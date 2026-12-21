#include <omega_pbr_editor/scene_template/register_scene_templates.hpp>

#include <omega_editor/scene_template/scene_template_registry.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr_editor/scene_template/templates/basic_scene_template.hpp>
#include <omega_pbr_editor/scene_template/templates/sponza_scene_template.hpp>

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

    registry.register_template<SponzaSceneTemplate>({.key = "sponza",
                                                     .name = "Sponza",
                                                     .description = "Atrium and lighting",
                                                     .icon = SceneTemplateIcon::Model,
                                                     .default_runtime = defaults});
}

} // namespace omega_editor
