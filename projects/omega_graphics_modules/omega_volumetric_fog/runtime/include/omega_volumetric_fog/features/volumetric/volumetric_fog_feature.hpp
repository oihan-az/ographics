#ifndef OMEGA_VOLUMETRIC_FOG_FEATURE_HPP
#define OMEGA_VOLUMETRIC_FOG_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/resource_handle.hpp>
#include <orendergraph/resource_descriptors.hpp>
#include <orendergraph/node_context/compute_context.hpp>

#include <omega_graphics/camera/camera_type.hpp>
#include <omega_ecs/entity/entity.hpp>
#include <omega/core/math/vector3.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector4.hpp>

#include <cstdint>
#include <vector>
#include <array>

namespace ogfx
{

class Image;
class ImageView;
class CommandBuffer;

} // namespace ogfx

namespace orendergraph
{

class RenderGraph;
template <typename TContext> class RenderGraphNode;

} // namespace orendergraph

namespace omega
{

class LightDataFeature;
class ShadowDataFeature;
class CameraSystem;
class TransformSystem;
class GraphicsSystem;

struct GpuVolumetricHistoryData
{
    Matrix4 view_projection;

    // XYZ: previous camera position
    // W: reserved
    Vector4 position;

    // XYZ: previous camera forward
    // w: previous depth distribution exponent
    Vector4 forward;

    // X: previous near depth
    // Y: previous far depth
    // Z: current sample blend factor
    // W: history validity
    Vector4 parameters;
};

static_assert(sizeof(GpuVolumetricHistoryData) == 112);

struct FroxelGridSettings
{
    bool operator==(const FroxelGridSettings&) const = default;

    uint32_t tile_size = 8;
    uint32_t depth_slices = 128;

    float max_distance = 100.0f;
    float depth_distribution = 0.6f;
};

struct VolumetricMediumSettings
{
    bool operator==(const VolumetricMediumSettings&) const = default;

    float extinction = 0.02f;

    Vector3 scattering_albedo{0.9f, 0.9f, 0.9f};

    float anisotropy = 0.6f;

    float base_height = 0.0f;
    float height_falloff = 0.1f;
};

struct VolumetricSamplingSettings
{
    bool operator==(const VolumetricSamplingSettings&) const = default;

    float jitter_strength = 1.0f;
};

struct VolumetricTemporalSettings
{
    bool operator==(const VolumetricTemporalSettings&) const = default;

    bool enabled = true;

    // Weight of the new sample, not the history
    float blend_factor = 0.1f;

    // Variance clipping
    bool variance_clipping_enabled = true;
    float variance_gamma = 1.5f;

    // Minimum neighborhood uncertainty
    float absolute_uncertainty = 0.00001f;
    float relative_uncertainty = 0.05f;
};

struct VolumetricLightingSettings
{
    bool operator==(const VolumetricLightingSettings&) const = default;

    float punctual_attenuation_scale = 1.0f;
    float spot_cone_filter_scale = 2.0f;

    float spot_cone_filter_start = 0.5f;
    float spot_cone_filter_end = 2.0f;

    uint32_t spot_cone_axial_samples = 3;
    uint32_t spot_cone_angular_samples = 2;
};

struct VolumetricSpatialFilterSettings
{
    bool operator==(const VolumetricSpatialFilterSettings&) const = default;

    float strength = 0.5f;
    Vector3 axis_scale{1.0f, 1.0f, 1.0f};
};

struct VolumetricFogSettings
{
    FroxelGridSettings grid;
    VolumetricMediumSettings medium;
    VolumetricSamplingSettings sampling;
    VolumetricTemporalSettings temporal;
    VolumetricSpatialFilterSettings spatial_filter;
    VolumetricLightingSettings lighting;
    bool enabled = true;
};

void validate_volumetric_fog_settings(const VolumetricFogSettings& settings);

struct FroxelGridSize
{
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t depth = 0;

    bool operator==(const FroxelGridSize&) const = default;
};

struct FroxelVolume
{
    orendergraph::ResourceHandle<ogfx::Image> image;
    orendergraph::ResourceHandle<ogfx::ImageView> view;
};

struct FroxelDepthRange
{
    float near_depth = 0.0f;
    float far_depth = 0.0f;
};

struct VolumetricFogFeatureDesc
{
    Entity camera;
    CameraType camera_type;

    orendergraph::ResourceHandle<ogfx::Image> scene_image;
    orendergraph::ResourceHandle<ogfx::ImageView> scene_image_view;

    orendergraph::ResourceHandle<ogfx::Image> depth_image;
    orendergraph::ResourceHandle<ogfx::ImageView> depth_image_view;

    LightDataFeature& lights;
    ShadowDataFeature& shadows;

    CameraSystem& cameras;
    TransformSystem& transforms;
    GraphicsSystem& graphics;

    VolumetricFogSettings settings{};
};

class VolumetricFogFeature : public orenderer::IRenderFeature
{
  public:
    VolumetricFogFeature(const VolumetricFogFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    void set_camera(Entity camera, CameraType camera_type);
    void set_medium(const VolumetricMediumSettings& medium);
    void set_temporal(const VolumetricTemporalSettings& temporal);
    void set_sampling(const VolumetricSamplingSettings& sampling);
    void set_froxel_grid(const FroxelGridSettings& grid);
    void set_spatial_filter(const VolumetricSpatialFilterSettings& spatial_filter);
    void set_lighting(const VolumetricLightingSettings& lighting);

    FroxelDepthRange camera_depth_range() const;

    const VolumetricFogSettings& settings() const { return m_desc.settings; }
    void set_enabled(bool enabled)
    {
        if (m_desc.settings.enabled == enabled)
            return;
        m_desc.settings.enabled = enabled;
        invalidate_history();
    }
    const FroxelGridSize& grid_size() const { return m_grid_size; }

    const FroxelVolume& raw_scattering_volume() const { return m_raw_scattering_volume; }
    const FroxelVolume& scattering_volume() const { return m_scattering_volumes[m_current_volume_index]; }
    const FroxelVolume& history_volume() const { return m_scattering_volumes[m_current_volume_index ^ 1u]; }
    const FroxelVolume& integrated_volume() const { return m_integrated_volume; }

    bool history_valid() { return m_history_valid; }
    void invalidate_history() { m_history_valid = false; }

    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* injection_node() const { return m_injection_node; }
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* integration_node() const { return m_integration_node; }
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* temporal_node() const { return m_temporal_node; }
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* composition_node() const { return m_composition_node; }

    orendergraph::ResourceHandle<ogfx::Image> out_image() const { return m_out_image; }
    orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const { return m_out_image_view; }

  private:
    VolumetricFogFeatureDesc m_desc;

    uint32_t m_frame_index = 0;

    FroxelGridSize m_grid_size;

    FroxelVolume m_raw_scattering_volume;

    static constexpr uint32_t scattering_volume_count = 2;
    std::array<FroxelVolume, scattering_volume_count> m_scattering_volumes;
    uint32_t m_current_volume_index = 0;
    bool m_history_valid = false;
    bool m_scattering_volumes_initialized = false;

    FroxelVolume m_integrated_volume;

    GpuVolumetricHistoryData m_previous_camera{};
    GpuVolumetricHistoryData m_current_camera{};

    struct FrameResources
    {
        orendergraph::ResourceHandle<ogfx::Buffer> history_data;
    };

    std::vector<FrameResources> m_frame_resources;

    void create_history_resources(orendergraph::RenderGraph& rg);

    void update_history_data(orendergraph::RenderGraph& rg);

    void advance_history();

    FroxelGridSize calculate_grid_size() const;

    void create_volume_resources(orendergraph::RenderGraph& rg);
    void create_volume(orendergraph::RenderGraph& rg, FroxelVolume& volume, const FroxelGridSize& size);

    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_injection_node = nullptr;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_integration_node = nullptr;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_temporal_node = nullptr;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_composition_node = nullptr;

    orendergraph::ResourceHandle<ogfx::Image> m_out_image;
    orendergraph::ResourceHandle<ogfx::ImageView> m_out_image_view;
    orendergraph::ResourceHandle<ogfx::Sampler> m_volume_sampler;

    void create_output_resources(orendergraph::RenderGraph& rg);
    void create_resources(orendergraph::RenderGraph& rg);

    void add_nodes(orendergraph::RenderGraph& rg);
    void add_injection_node(orendergraph::RenderGraph& rg);
    void add_integration_node(orendergraph::RenderGraph& rg);
    void add_temporal_node(orendergraph::RenderGraph& rg);
    void add_composition_node(orendergraph::RenderGraph& rg);

    void describe_injection_pipeline(orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc);
    void describe_integration_pipeline(orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc);
    void describe_temporal_pipeline(orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc);
    void describe_composition_pipeline(orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc);

    orendergraph::ResourceWriteDesc injection_resource_write() const;
    orendergraph::ResourceWriteDesc integration_resource_write(uint32_t volume_index) const;
    orendergraph::ResourceWriteDesc temporal_resource_write(uint32_t frame_index, uint32_t volume_index) const;
    orendergraph::ResourceWriteDesc composition_resource_write() const;

    void execute_injection(ogfx::CommandBuffer& cmd);
    void execute_integration(ogfx::CommandBuffer& cmd);
    void execute_temporal(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);
    void execute_composition(ogfx::CommandBuffer& cmd);

    void update_dispatch_dimensions();
    void update_resource_sets(orendergraph::RenderGraph& rg);

    void prepare_scattering_volumes(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);
    void finish_temporal_reconstruction(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);

    orendergraph::RenderGraph* m_render_graph = nullptr;
};

} // namespace omega

#endif // OMEGA_VOLUMETRIC_FOG_FEATURE_HPP
