#ifndef ORENDERER_RENDER_FEATURE_HPP
#define ORENDERER_RENDER_FEATURE_HPP

namespace orenderer
{

class RenderFeatureContext;

class IRenderFeature
{
  public:
    virtual ~IRenderFeature() = default;

    // Owners can service structural changes between frames, before acquiring the next image
    virtual bool take_pipeline_rebuild_request() { return false; }

    virtual void build(RenderFeatureContext& ctx) = 0;
    virtual void on_swapchain_recreated(RenderFeatureContext& ctx) {};
};

} // namespace orenderer

#endif // ORENDERER_RENDER_FEATURE_HPP
