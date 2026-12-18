#include <omega_pbr_editor/scene_template/register_scene_templates.hpp>

#include <omega_editor/scene_template/scene_template_registry.hpp>
#include <omega_pbr_editor/scene_template/templates/basic_scene_template.hpp>
#include <omega_pbr_editor/scene_template/templates/sponza_scene_template.hpp>

namespace omega_editor
{

void register_scene_templates(SceneTemplateRegistry& registry)
{
    registry.register_template<BasicSceneTemplate>({.key = "basic",
                                                    .name = "Basic Scene",
                                                    .description = "Atmosphere and sun",
                                                    .icon = SceneTemplateIcon::Atmosphere});

    registry.register_template<SponzaSceneTemplate>(
        {.key = "sponza", .name = "Sponza", .description = "Atrium and lighting", .icon = SceneTemplateIcon::Model});
}

} // namespace omega_editor
