#ifndef OMEGA_EDITOR_PREVIEW_PIPELINE_HPP
#define OMEGA_EDITOR_PREVIEW_PIPELINE_HPP

#include <omega_graphics/assets/rendering/asset_prepared_pipeline.hpp>
#include <omega_graphics/assets/residency/asset_request.hpp>
#include <omega_graphics/render_extent.hpp>
#include <omega_graphics/render_view.hpp>
#include <omega_graphics/render_view_pose.hpp>
#include <ogfx/format.hpp>
#include <omega_editor/rendering/preview_scene.hpp>

namespace omega_editor
{

class PreviewPipeline : public omega::AssetPreparedPipeline
{
  public:
    using omega::AssetPreparedPipeline::AssetPreparedPipeline;

    bool set_scene(const PreviewScene& scene);
    void prepare(omega::AssetUsageContext&) override;
    bool prepare_preview(omega::AssetUsageContext&, omega::AssetPriority);

    void set_copy_target(ogfx::Image* image);
    bool copy_recorded() const;
    omega::RenderExtent extent() const;

    // Opt in only when the graph can execute without a scene or a copy target
    virtual bool needs_warmup() const { return false; }
    virtual ogfx::Format output_format() const = 0;
    virtual orendergraph::ResourceHandle<ogfx::Image> out_image() const = 0;
    virtual orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const = 0;

  protected:
    // Called after the concrete pipeline has created its output resources
    void setup_preview();

    const omega::RenderView& view() const { return m_view; }
    const omega::RenderViewPose& view_pose() const { return m_view_pose; }

    virtual bool configure_scene(const PreviewScene&) = 0;
    virtual bool prepare_scene(omega::AssetUsageContext&, omega::AssetPriority) = 0;

  private:
    omega::RenderExtent m_extent{256, 256};
    omega::RenderView m_view;
    omega::RenderViewPose m_view_pose;

    ogfx::Image* m_copy_target = nullptr;
    bool m_scene_configured = false;
    bool m_scene_ready = false;
    bool m_copy_recorded = false;

    void setup_camera();
    void add_copy_node();
    void copy_output(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREVIEW_PIPELINE_HPP
