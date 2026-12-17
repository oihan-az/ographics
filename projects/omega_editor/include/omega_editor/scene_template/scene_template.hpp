#ifndef OMEGA_EDITOR_SCENE_TEMPLATE_HPP
#define OMEGA_EDITOR_SCENE_TEMPLATE_HPP

#include <omega_editor/scene_template/scene_template_context.hpp>

namespace omega
{

class LoadingSequence;

} // namespace omega

namespace omega_editor
{

// One instance per initial scene creation. The loading executor completes all
// preparation stages before instantiate is called on the main thread
class SceneTemplate
{
  public:
    virtual ~SceneTemplate() = default;

    virtual void add_loading_stages(omega::LoadingSequence&, SceneTemplateContext) {}
    virtual void instantiate(SceneTemplateContext context) = 0;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCENE_TEMPLATE_HPP
