#ifndef OMEGA_EDITOR_PREVIEW_PIPELINE_HPP
#define OMEGA_EDITOR_PREVIEW_PIPELINE_HPP

#include <orenderer/render_pipeline.hpp>

#include <omega_editor/rendering/static_light_data_feature.hpp>
#include <omega_editor/rendering/empty_shadow_data_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/material_data_feature.hpp>
#include <omega_editor/rendering/constant_cubemap_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/brdf_lut_gen.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/pbr_opaque_feature.hpp>

#include <omega/graphics/render_extent.hpp>
#include <omega/graphics/render_view.hpp>
#include <omega/graphics/render_view_pose.hpp>

#include <omega/mesh/mesh_handle.hpp>

#include <omega/material/materials/opaque_material.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>

namespace omega_editor
{

struct PreviewPipelineDesc
{
    omega::GraphicsSystem& graphics;
    omega::MaterialUsage& material_usage;
};

class PreviewPipeline : public orenderer::RenderPipeline
{
  public:
    using RenderPipeline::RenderPipeline;

    void setup(PreviewPipelineDesc& desc);

    void set_material(omega::MaterialHandle<omega::PbrOpaqueMaterial> material);
    void set_mesh(omega::MeshHandle mesh);

    void set_material_preview(omega::MaterialHandle<omega::PbrOpaqueMaterial> material);
    bool set_mesh_preview(omega::MeshHandle mesh);
    bool supports_mesh_preview(omega::MeshHandle mesh) const;

    void set_copy_target(ogfx::Image* image);

    bool copy_recorded() const;

    omega::RenderExtent extent() const;

    orendergraph::ResourceHandle<ogfx::Image> out_image() const;
    orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const;

  private:

    omega::MeshHandle m_mesh;

    omega::GraphicsSystem* m_graphics = nullptr;

    omega::MeshHandle m_sphere_mesh;

    omega::Matrix4 m_model{1.0f};

    omega::MeshHandle m_framed_mesh;

    omega::Matrix4 m_framed_mesh_model{1.0f};

    omega::RenderExtent m_extent{256, 256};

    omega::RenderView m_view;
    omega::RenderViewPose m_view_pose;

    void setup_camera();

    ogfx::Image* m_copy_target = nullptr;

    bool m_has_render_item = false;
    bool m_copy_recorded = false;

    void add_copy_node();

    void copy_output(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);

    StaticLightDataFeature* m_light_data_feature = nullptr;
    EmptyShadowDataFeature* m_shadow_data_feature = nullptr;
    ConstantCubemapFeature* m_irradiance_map = nullptr;
    ConstantCubemapFeature* m_environment_map = nullptr;
    omega::BrdfLutGen* m_brdf_lut_gen = nullptr;
    omega::PbrOpaqueRenderFeature* m_pbr_opaque_feature = nullptr;

    using PreviewMaterialDataFeature = omega::TypedMaterialDataFeature<omega::OpaqueMaterial, omega::PbrOpaqueMaterial>;
    PreviewMaterialDataFeature* m_material_data_feature = nullptr;
    omega::MaterialUsage* m_material_usage = nullptr;
    omega::MaterialHandle<omega::PbrOpaqueMaterial> m_material;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREVIEW_PIPELINE_HPP