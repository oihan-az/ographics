#ifndef OMEGA_PBR_SCENE_DATA_FEATURE_HPP
#define OMEGA_PBR_SCENE_DATA_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/resource_set_context.hpp>

#include <omega_graphics/gpu_scene/gpu_camera.hpp>
#include <omega_graphics/gpu_scene/gpu_geometry.hpp>
#include <omega_graphics/gpu_scene/gpu_instance.hpp>
#include <omega_graphics/gpu_scene/gpu_material_reference.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_buffer.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_texture_table.hpp>
#include <omega_graphics/resources/gpu_dynamic_buffer.hpp>

#include <omega_opaque_material/gpu_scene/gpu_opaque_material.hpp>
#include <omega_pbr_surface/gpu_scene/gpu_pbr_opaque_material.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace omega
{

struct PbrGpuScene;

class PbrSceneDataFeature final : public orenderer::IRenderFeature
{
  public:
    enum Binding : uint32_t
    {
        Camera,
        Geometries,
        Instances,
        References,
        Opaque,
        Pbr,
        BindingCount
    };

    struct TextureBudget
    {
        uint32_t capacity = 0;
        uint32_t required = 0;
        uint32_t peak = 0;

        bool fits() const { return capacity != 0 && required <= capacity; }
    };

    const TextureBudget& texture_budget() const { return m_texture_budget; }

    struct FrameResources
    {
        DynamicBuffer camera;

        GpuSceneBuffer<GpuGeometry> geometries;
        GpuSceneBuffer<GpuInstance> instances;
        GpuSceneBuffer<uint32_t> command_instances;
        DynamicBuffer indirect_commands;

        GpuSceneBuffer<GpuMaterialReference> references;
        GpuSceneBuffer<GpuOpaqueMaterial> opaque;
        GpuSceneBuffer<GpuPbrOpaqueMaterial> pbr;

        std::array<uint64_t, BindingCount> bound_revisions{};
        GpuSceneTextureTable::BindingState texture_bindings;
    };

    explicit PbrSceneDataFeature(uint32_t frame_count) : m_frame_count(frame_count) {}

    void build(orenderer::RenderFeatureContext& ctx) override;

    void declare_reads(orendergraph::IRenderGraphNode& geometry, orendergraph::IRenderGraphNode& lighting,
                       orendergraph::IRenderGraphNode& shadows) const;

    void upload(uint32_t slot, const PbrGpuScene& scene, const GpuCamera& camera);

    const FrameResources& frame(uint32_t slot) const { return m_frames.at(slot); }

    const ogfx::ResourceSetLayout* layout() const { return m_sets.resource_set_layouts.at(0); }

    ogfx::ResourceSet* resource_set(uint32_t slot) const { return m_sets.resource_sets.at(slot); }

    const ogfx::ResourceSetLayout* texture_layout() const { return m_texture_sets.resource_set_layouts.at(0); }
    ogfx::ResourceSet* texture_set(uint32_t slot) const { return m_texture_sets.resource_sets.at(slot); }

  private:
    void ensure_texture_capacity(uint32_t slot, uint32_t required);
    void update_descriptors(uint32_t slot);
    TextureBudget m_texture_budget{};
    orendergraph::ResourceSetContext m_sets;
    orendergraph::ResourceSetContext m_texture_sets;
    orendergraph::ResourceHandle<ogfx::Sampler> m_material_sampler;

    orendergraph::RenderGraph* m_graph = nullptr;
    uint32_t m_frame_count;

    std::vector<FrameResources> m_frames;
};

} // namespace omega

#endif // OMEGA_PBR_SCENE_DATA_FEATURE_HPP
