#ifndef OMEGA_GRAPHICS_ASSET_PREPARED_PIPELINE_HPP
#define OMEGA_GRAPHICS_ASSET_PREPARED_PIPELINE_HPP

#include <orenderer/render_pipeline.hpp>
#include <omega/graphics/assets/lifetime/gpu_submission_tracker.hpp>

namespace omega
{

class AssetPreparedPipeline : public orenderer::RenderPipeline
{
  public:
    using orenderer::RenderPipeline::RenderPipeline;
    virtual void prepare(AssetUsageContext&) = 0;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_PREPARED_PIPELINE_HPP
