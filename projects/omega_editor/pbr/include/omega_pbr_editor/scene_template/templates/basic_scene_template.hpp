#ifndef OMEGA_EDITOR_BASIC_SCENE_TEMPLATE_HPP
#define OMEGA_EDITOR_BASIC_SCENE_TEMPLATE_HPP

#include <omega_editor/scene_template/scene_template.hpp>

namespace omega_editor
{

class BasicSceneTemplate final : public SceneTemplate
{
  public:
    void instantiate(SceneTemplateContext context) override;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_BASIC_SCENE_TEMPLATE_HPP
