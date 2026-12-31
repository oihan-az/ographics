#ifndef OMEGA_EDITOR_PBR_PREVIEW_PIPELINE_HPP
#define OMEGA_EDITOR_PBR_PREVIEW_PIPELINE_HPP

#include <omega_editor/rendering/preview_pipeline.hpp>
#include <omega_graphics/render_item.hpp>
#include <omega_pbr_surface/material/materials/pbr_opaque_material.hpp>

#include <vector>

namespace omega
{
class GraphicsSystem;
class PbrOpaqueRenderFeature;
class ToneMappingFeature;
} // namespace omega

namespace omega_editor
{

struct PbrPreviewPipelineDesc
{
    omega::GraphicsSystem& graphics;
};

class PbrPreviewPipeline : public PreviewPipeline
{
  public:
    using PreviewPipeline::PreviewPipeline;

    void setup(PbrPreviewPipelineDesc& desc);

    bool needs_warmup() const override { return true; }
    ogfx::Format output_format() const override;
    orendergraph::ResourceHandle<ogfx::Image> out_image() const override;
    orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const override;

  protected:
    bool configure_scene(const PreviewScene&) override;
    bool prepare_scene(omega::AssetUsageContext&, omega::AssetPriority) override;

  private:
    omega::GraphicsSystem* m_graphics = nullptr;
    omega::MaterialHandle<omega::PbrOpaqueMaterial> m_default_material;
    std::vector<omega::RenderItem<omega::PbrOpaqueMaterial>> m_items;
    omega::PbrOpaqueRenderFeature* m_pbr_opaque_feature = nullptr;
    omega::ToneMappingFeature* m_tone_mapping = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PBR_PREVIEW_PIPELINE_HPP
