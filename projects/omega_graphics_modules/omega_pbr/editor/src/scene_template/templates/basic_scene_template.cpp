#include <omega_pbr_editor/scene_template/templates/basic_scene_template.hpp>

#include <omega_pbr_editor/scene_template/default_scene_environment.hpp>

namespace omega_editor
{

void BasicSceneTemplate::instantiate(SceneTemplateContext context)
{
    create_default_scene_environment(context.entities, context.components);
}

} // namespace omega_editor
