#ifndef OMEGA_EDITOR_PANEL_RENDER_FEATURES_HPP
#define OMEGA_EDITOR_PANEL_RENDER_FEATURES_HPP

#include <omega_editor/layout/panel_content.hpp>

namespace orenderer
{

class RenderPipeline;

} // namespace orenderer

namespace omega_editor
{

class RenderFeatureEditorRegistry;

class RenderFeaturesPanel : public PanelContent
{
  public:
    RenderFeaturesPanel(RenderFeatureEditorRegistry& registry);

    void set_pipeline(orenderer::RenderPipeline& pipeline);

    const char* title() const override;
    void render() override;

  private:
    RenderFeatureEditorRegistry& m_registry;
    orenderer::RenderPipeline* m_pipeline = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PANEL_RENDER_FEATURES_HPP
