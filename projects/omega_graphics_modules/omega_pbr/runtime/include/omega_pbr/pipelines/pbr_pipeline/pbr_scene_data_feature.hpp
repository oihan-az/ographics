#ifndef OMEGA_PBR_SCENE_DATA_FEATURE_HPP
#define OMEGA_PBR_SCENE_DATA_FEATURE_HPP

#include <orenderer/render_feature.hpp>

#include <omega_graphics/gpu_scene/gpu_camera.hpp>
#include <omega_graphics/gpu_scene/gpu_geometry.hpp>
#include <omega_graphics/gpu_scene/gpu_instance.hpp>
#include <omega_graphics/gpu_scene/gpu_material_reference.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_buffer.hpp>
#include <omega_graphics/resources/gpu_dynamic_buffer.hpp>

#include <omega_opaque_material/gpu_scene/gpu_opaque_material.hpp>
#include <omega_pbr_surface/gpu_scene/gpu_pbr_opaque_material.hpp>

#include <cstdint>
#include <vector>

namespace omega
{

struct PbrGpuScene;

class PbrSceneDataFeature final : public orenderer::IRenderFeature
{
  public:
    struct FrameResources
    {
        DynamicBuffer camera;

        GpuSceneBuffer<GpuGeometry> geometries;
        GpuSceneBuffer<GpuInstance> instances;

        GpuSceneBuffer<GpuMaterialReference> references;
        GpuSceneBuffer<GpuOpaqueMaterial> opaque;
        GpuSceneBuffer<GpuPbrOpaqueMaterial> pbr;
    };

    explicit PbrSceneDataFeature(uint32_t frame_count) : m_frame_count(frame_count) {}

    void build(orenderer::RenderFeatureContext& ctx) override;

    void upload(uint32_t slot, const PbrGpuScene& scene, const GpuCamera& camera);

    const FrameResources& frame(uint32_t slot) const { return m_frames.at(slot); }

  private:
    orendergraph::RenderGraph* m_graph = nullptr;
    uint32_t m_frame_count;

    std::vector<FrameResources> m_frames;
};

} // namespace omega

#endif // OMEGA_PBR_SCENE_DATA_FEATURE_HPP
