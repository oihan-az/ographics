#include <omega_volumetric_fog/features/volumetric/volumetric_fog_feature.hpp>
#include <omega_lights/features/lighting/light_data_feature.hpp>
#include <omega_shadows/features/shadows/shadow_data_feature.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/swapchain.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/sampler.hpp>

#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/camera/camera_system.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega_graphics/loader/loader.hpp>
#include <omega_lights/resources/gpu_light_data.hpp>

#include <cassert>
#include <cmath>
#include <stdexcept>
#include <filesystem>

namespace omega
{

namespace
{

constexpr uint32_t injection_workgroup_size = 4;
constexpr uint32_t temporal_workgroup_size = 4;
constexpr uint32_t integration_workgroup_size = 8;
constexpr uint32_t composition_workgroup_size = 8;

struct FroxelCameraConstants
{
    Matrix4 inverse_view_projection;

    // xyz: world-space camera position
    // w: maximum volumetric distance
    Vector4 position;

    // xyz: world-space camera forward direction
    // w: depth distribution
    Vector4 forward;
};

static_assert(sizeof(FroxelCameraConstants) == 96);

struct FogCompositionConstants
{
    FroxelCameraConstants camera;
    uint32_t enabled;
    uint32_t padding[3]{};
};
static_assert(offsetof(FogCompositionConstants, enabled) == 96);
static_assert(sizeof(FogCompositionConstants) == 112);

struct FroxelTemporalConstants
{
    FroxelCameraConstants camera;

    float variance_gamma;
    float absolute_uncertainty;
    float relative_uncertainty;
    uint32_t variance_clipping_enabled;
};

static_assert(sizeof(FroxelTemporalConstants) == 112);
static_assert(offsetof(FroxelTemporalConstants, variance_gamma) == 96);
static_assert(offsetof(FroxelTemporalConstants, absolute_uncertainty) == 100);
static_assert(offsetof(FroxelTemporalConstants, relative_uncertainty) == 104);
static_assert(offsetof(FroxelTemporalConstants, variance_clipping_enabled) == 108);

struct FroxelIntegrationConstants
{
    FroxelCameraConstants camera;

    // x: global filter strength
    // yzw: XYZ axis multipliers
    Vector4 filtering;
};

static_assert(sizeof(FroxelIntegrationConstants) == 112);

struct FroxelInjectionConstants
{
    FroxelCameraConstants camera;

    // xyz: scattering albedo
    // w: anisotropy
    Vector4 medium;

    uint32_t directional_light_count;
    uint32_t point_light_count;
    uint32_t spot_light_count;
    float extinction;

    float base_height;
    float height_falloff;
    float jitter_strength;
    uint32_t frame_index;

    // x: punctual attenuation scale, y: spotlight cone filter scale
    // z: cone filter start, w: cone filter end
    Vector4 lighting;

    uint32_t spot_cone_axial_samples;
    uint32_t spot_cone_angular_samples;
    uint32_t lighting_padding[2];
};

static_assert(sizeof(FroxelInjectionConstants) == 176);
static_assert(offsetof(FroxelInjectionConstants, lighting) == 144);
static_assert(offsetof(FroxelInjectionConstants, spot_cone_axial_samples) == 160);
static_assert(offsetof(FroxelInjectionConstants, spot_cone_angular_samples) == 164);

uint32_t divide_round_up(uint32_t value, uint32_t divisor)
{
    return value / divisor + (value % divisor != 0);
}

void validate_froxel_grid(const FroxelGridSettings& grid)
{
    if (grid.tile_size == 0)
        throw std::invalid_argument("Invalid froxel tile size");

    if (grid.depth_slices == 0)
        throw std::invalid_argument("Invalid froxel depth slice count");

    if (!std::isfinite(grid.max_distance) || grid.max_distance <= 0.0f)
        throw std::invalid_argument("Invalid volumetric distance");

    if (!std::isfinite(grid.depth_distribution) || grid.depth_distribution < 0.0f || grid.depth_distribution > 2.0f)
        throw std::invalid_argument("Invalid froxel depth distribution");
}

void validate_medium(const VolumetricMediumSettings& medium)
{
    if (!std::isfinite(medium.extinction) || medium.extinction < 0.0f)
    {
        throw std::invalid_argument("Invalid volumetric extinction");
    }

    const auto valid_albedo = [](float value)
    {
        return value >= 0.0f && value <= 1.0f;
    };

    if (!valid_albedo(medium.scattering_albedo.x) || !valid_albedo(medium.scattering_albedo.y) ||
        !valid_albedo(medium.scattering_albedo.z))
    {
        throw std::invalid_argument("Invalid volumetric scattering albedo");
    }

    if (!(medium.anisotropy > -1.0f && medium.anisotropy < 1.0f))
    {
        throw std::invalid_argument("Invalid volumetric anisotropy");
    }

    if (!std::isfinite(medium.base_height))
    {
        throw std::invalid_argument("Invalid volumetric base height");
    }

    if (!std::isfinite(medium.height_falloff) || medium.height_falloff < 0.0f)
    {
        throw std::invalid_argument("Invalid volumetric height falloff");
    }
}

void validate_lighting(const VolumetricLightingSettings& lighting)
{
    if (!std::isfinite(lighting.punctual_attenuation_scale) || lighting.punctual_attenuation_scale < 0.0f)
    {
        throw std::invalid_argument("Invalid punctual attenuation scale");
    }

    if (!std::isfinite(lighting.spot_cone_filter_scale) || lighting.spot_cone_filter_scale < 0.0f)
    {
        throw std::invalid_argument("Invalid spotlight cone filter scale");
    }

    if (!std::isfinite(lighting.spot_cone_filter_start) || !std::isfinite(lighting.spot_cone_filter_end) ||
        lighting.spot_cone_filter_start < 0.0f || lighting.spot_cone_filter_end <= lighting.spot_cone_filter_start)
    {
        throw std::invalid_argument("Invalid spotlight cone filter transition");
    }

    if (lighting.spot_cone_axial_samples < 1u || lighting.spot_cone_axial_samples > 5u ||
        lighting.spot_cone_angular_samples < 1u || lighting.spot_cone_angular_samples > 5u)
    {
        throw std::invalid_argument("Invalid spotlight cone quadrature order");
    }
}

void validate_spatial_filter(const VolumetricSpatialFilterSettings& spatial_filter)
{
    const auto valid_strength = [](float value)
    {
        return std::isfinite(value) && value >= 0.0f && value <= 1.0f;
    };

    if (!valid_strength(spatial_filter.strength) || !valid_strength(spatial_filter.axis_scale.x) ||
        !valid_strength(spatial_filter.axis_scale.y) || !valid_strength(spatial_filter.axis_scale.z))
    {
        throw std::invalid_argument("Invalid volumetric spatial filter settings");
    }
}

void validate_temporal(const VolumetricTemporalSettings& temporal)
{
    if (!std::isfinite(temporal.blend_factor))
        throw std::invalid_argument("Invalid volumetric temporal blend factor");

    if (!std::isfinite(temporal.variance_gamma) || temporal.variance_gamma < 0.0f)
        throw std::invalid_argument("Invalid volumetric variance clipping tolerance");

    if (!std::isfinite(temporal.absolute_uncertainty) || temporal.absolute_uncertainty < 0.0f ||
        !std::isfinite(temporal.relative_uncertainty) || temporal.relative_uncertainty < 0.0f)
    {
        throw std::invalid_argument("Invalid volumetric history uncertainty");
    }
}

ogfx::ResourceBindingDesc resource_binding(uint32_t binding, ogfx::ResourceType type)
{
    ogfx::ResourceBindingDesc result{};
    result.binding = binding;
    result.type = type;
    result.array_count = 1;
    result.stages = ogfx::ShaderStageFlags::Compute;

    return result;
}

orendergraph::ImageBinding image_binding(uint32_t binding, orendergraph::ResourceHandle<ogfx::ImageView> view,
                                         ogfx::ImageState state)
{
    orendergraph::ImageBinding result{};
    result.binding = binding;
    result.image_view = view;
    result.image_state = state;

    return result;
}

orendergraph::SamplerBinding sampler_binding(uint32_t binding, orendergraph::ResourceHandle<ogfx::Sampler> sampler)
{
    orendergraph::SamplerBinding result{};
    result.binding = binding;
    result.sampler = sampler;

    return result;
}

ogfx::ShaderDesc compute_shader(const std::filesystem::path& path)
{
    ogfx::ShaderDesc result{};
    result.stage = ogfx::ShaderStage::Compute;
    result.entry_point = "CSMain";
    result.bytecode = load_shader(path);

    return result;
}

void describe_inline_constants(orendergraph::ComputeContext::Desc& desc, uint32_t size)
{
    ogfx::InlineConstantRange range{};
    range.stages = ogfx::ShaderStageFlags::Compute;
    range.offset = 0;
    range.size = size;

    desc.inline_constants_ranges.push_back(range);
}

void bind_set(ogfx::CommandBuffer& cmd, const orendergraph::ComputeContext& ctx, uint32_t set_index,
              ogfx::ResourceSet* resource_set)
{
    ogfx::ResourceSetBindInfo binding{};
    binding.layout = ctx.pipeline_layout;
    binding.pipeline_type = ogfx::PipelineType::Compute;
    binding.set_index = set_index;
    binding.resource_set = resource_set;

    cmd.bind_resource_set(binding);
}

void transition_image(ogfx::CommandBuffer& cmd, ogfx::Image* image, ogfx::ImageState old_state,
                      ogfx::ImageState new_state)
{
    ogfx::ImageTransitionInfo info{};
    info.image = image;
    info.old_state = old_state;
    info.new_state = new_state;
    info.aspect = ogfx::ImageAspect::Color;
    info.mip_level_count = image->mip_levels();
    info.array_layer_count = image->array_layers();

    cmd.transition_image(info);
}

FroxelCameraConstants make_camera_constants(const VolumetricFogFeatureDesc& desc)
{
    const CameraData camera = desc.cameras.get_camera_data(desc.camera, desc.camera_type);
    const Matrix4 camera_world = desc.transforms.get_world_matrix(desc.camera);
    const Vector3 forward = normalize(Vector3(camera_world * Vector4(0.0f, 0.0f, -1.0f, 0.0f)));

    FroxelCameraConstants result{};

    result.inverse_view_projection = omega::inverse(camera.view_projection);
    result.position = Vector4(Vector3(camera_world[3]), desc.settings.grid.max_distance);
    result.forward = Vector4(forward, desc.settings.grid.depth_distribution);

    return result;
}

template <typename T>
void push_constants(ogfx::CommandBuffer& cmd, const orendergraph::ComputeContext& ctx, const T& constants)
{
    ogfx::InlineConstantsInfo info{};
    info.layout = ctx.pipeline_layout;
    info.stages = ogfx::ShaderStageFlags::Compute;
    info.offset = 0;
    info.size = sizeof(T);
    info.data = &constants;

    cmd.set_inline_constants(info);
}

float reconstruct_camera_depth(const FroxelCameraConstants& camera, float depth)
{
    const Vector4 clip_position(0.0f, 0.0f, depth, 1.0f);
    const Vector4 world = camera.inverse_view_projection * clip_position;
    const Vector3 world_position = Vector3(world) / world.w;
    return dot(world_position - Vector3(camera.position), Vector3(camera.forward));
}

GpuVolumetricHistoryData make_history_data(const FroxelCameraConstants& camera, const Matrix4& view_projection)
{
    const float near_depth = reconstruct_camera_depth(camera, 0.0f);
    const float camera_far_depth = reconstruct_camera_depth(camera, 1.0f);
    const float far_depth = std::max(near_depth, std::min(camera_far_depth, camera.position.w));

    GpuVolumetricHistoryData result{};
    result.view_projection = view_projection;
    result.position = Vector4(Vector3(camera.position), 0.0f);
    result.forward = camera.forward;
    result.parameters = Vector4(near_depth, far_depth, 0.0f, 0.0f);

    return result;
}

uint32_t temporal_set_index(uint32_t frame_index, uint32_t volume_index)
{
    return frame_index * 2u + volume_index;
}

} // namespace

VolumetricFogFeature::VolumetricFogFeature(const VolumetricFogFeatureDesc& desc) : m_desc(desc)
{
    validate_volumetric_fog_settings(m_desc.settings);
}

void VolumetricFogFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    m_render_graph = &rg;

    create_volume_resources(rg);
    create_history_resources(rg);
    create_resources(rg);

    add_nodes(rg);
}

void VolumetricFogFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    const auto& swapchain = m_desc.graphics.swapchain();
    if (swapchain.width() == 0 || swapchain.height() == 0)
        return;

    create_volume_resources(rg);
    create_output_resources(rg);

    invalidate_history();

    update_resource_sets(rg);
    update_dispatch_dimensions();
}

void VolumetricFogFeature::set_camera(Entity camera, CameraType camera_type)
{
    if (m_desc.camera != camera || m_desc.camera_type != camera_type)
    {
        invalidate_history();
    }

    m_desc.camera = camera;
    m_desc.camera_type = camera_type;
}

void VolumetricFogFeature::set_medium(const VolumetricMediumSettings& medium)
{
    validate_medium(medium);
    invalidate_history();
    m_desc.settings.medium = medium;
}

void VolumetricFogFeature::set_temporal(const VolumetricTemporalSettings& temporal)
{
    validate_temporal(temporal);

    if (m_desc.settings.temporal.enabled != temporal.enabled)
        invalidate_history();

    m_desc.settings.temporal = temporal;
    m_desc.settings.temporal.blend_factor = std::clamp(temporal.blend_factor, 0.0f, 1.0f);
}

void VolumetricFogFeature::set_sampling(const VolumetricSamplingSettings& sampling)
{
    if (!std::isfinite(sampling.jitter_strength))
        throw std::invalid_argument("Invalid volumetric jitter strength");

    m_desc.settings.sampling = sampling;
    m_desc.settings.sampling.jitter_strength = std::clamp(sampling.jitter_strength, 0.0f, 1.0f);
}

void VolumetricFogFeature::set_froxel_grid(const FroxelGridSettings& grid)
{
    validate_froxel_grid(grid);

    const auto& previous = m_desc.settings.grid;
    const bool resolution_changed = previous.tile_size != grid.tile_size || previous.depth_slices != grid.depth_slices;

    m_desc.settings.grid = grid;

    invalidate_history();

    if (!resolution_changed || !m_render_graph)
        return;

    const auto& swapchain = m_desc.graphics.swapchain();
    if (swapchain.width() == 0 || swapchain.height() == 0)
        return;

    if (calculate_grid_size() == m_grid_size)
        return;

    m_desc.graphics.device().wait_idle();

    orendergraph::RenderGraph& rg = *m_render_graph;

    create_volume_resources(rg);
    update_resource_sets(rg);
    update_dispatch_dimensions();
}

void VolumetricFogFeature::set_spatial_filter(const VolumetricSpatialFilterSettings& spatial_filter)
{
    if (!std::isfinite(spatial_filter.strength) || !std::isfinite(spatial_filter.axis_scale.x) ||
        !std::isfinite(spatial_filter.axis_scale.y) || !std::isfinite(spatial_filter.axis_scale.z))
    {
        throw std::invalid_argument("Invalid volumetric spatial filter settings");
    }

    m_desc.settings.spatial_filter = spatial_filter;
    auto& settings = m_desc.settings.spatial_filter;
    settings.strength = std::clamp(settings.strength, 0.0f, 1.0f);
    settings.axis_scale.x = std::clamp(settings.axis_scale.x, 0.0f, 1.0f);
    settings.axis_scale.y = std::clamp(settings.axis_scale.y, 0.0f, 1.0f);
    settings.axis_scale.z = std::clamp(settings.axis_scale.z, 0.0f, 1.0f);
}

void VolumetricFogFeature::set_lighting(const VolumetricLightingSettings& lighting)
{
    validate_lighting(lighting);

    m_desc.settings.lighting = lighting;

    invalidate_history();
}

FroxelDepthRange VolumetricFogFeature::camera_depth_range() const
{
    const FroxelCameraConstants camera = make_camera_constants(m_desc);

    FroxelDepthRange result{};
    result.near_depth = reconstruct_camera_depth(camera, 0.0f);
    result.far_depth = reconstruct_camera_depth(camera, 1.0f);

    return result;
}

void VolumetricFogFeature::create_history_resources(orendergraph::RenderGraph& rg)
{
    m_frame_resources.resize(m_desc.graphics.max_frames_in_flight());

    ogfx::BufferDesc desc{};
    desc.size = sizeof(GpuVolumetricHistoryData);
    desc.usage = ogfx::BufferUsage::Storage;
    desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    for (FrameResources& frame : m_frame_resources)
    {
        frame.history_data = rg.create_resource<ogfx::Buffer>(desc);
    }
}

void VolumetricFogFeature::update_history_data(orendergraph::RenderGraph& rg)
{
    const uint32_t frame_index = m_desc.graphics.current_frame();
    const FrameResources& frame = m_frame_resources[frame_index];

    GpuVolumetricHistoryData history = m_previous_camera;
    history.parameters.z = std::clamp(m_desc.settings.temporal.blend_factor, 0.0f, 1.0f);
    history.parameters.w = m_history_valid && m_desc.settings.temporal.enabled ? 1.0f : 0.0f;

    ogfx::BufferWriteInfo write{};
    write.offset = 0;
    write.size = sizeof(GpuVolumetricHistoryData);
    write.data = &history;

    rg.get_resource(frame.history_data)->write(write);
}

void VolumetricFogFeature::advance_history()
{
    m_previous_camera = m_current_camera;
    m_history_valid = m_desc.settings.temporal.enabled && m_current_camera.parameters.y > m_current_camera.parameters.x;
    m_current_volume_index ^= 1u;
}

void validate_volumetric_fog_settings(const VolumetricFogSettings& settings)
{
    validate_froxel_grid(settings.grid);
    validate_medium(settings.medium);
    validate_lighting(settings.lighting);
    validate_spatial_filter(settings.spatial_filter);
    validate_temporal(settings.temporal);
}

FroxelGridSize VolumetricFogFeature::calculate_grid_size() const
{
    const auto& swapchain = m_desc.graphics.swapchain();
    const auto& settings = m_desc.settings.grid;

    FroxelGridSize size{};

    size.width = divide_round_up(swapchain.width(), settings.tile_size);
    size.height = divide_round_up(swapchain.height(), settings.tile_size);
    size.depth = settings.depth_slices;

    return size;
}

void VolumetricFogFeature::create_volume_resources(orendergraph::RenderGraph& rg)
{
    const FroxelGridSize size = calculate_grid_size();
    if (size.width == 0 || size.height == 0)
        return;

    if (size == m_grid_size)
        return;

    create_volume(rg, m_raw_scattering_volume, size);

    for (FroxelVolume& volume : m_scattering_volumes)
        create_volume(rg, volume, size);

    create_volume(rg, m_integrated_volume, size);

    m_grid_size = size;

    m_scattering_volumes_initialized = false;

    invalidate_history();
}

void VolumetricFogFeature::create_volume(orendergraph::RenderGraph& rg, FroxelVolume& volume,
                                         const FroxelGridSize& size)
{
    ogfx::ImageDesc desc{};
    desc.type = ogfx::ImageType::Image3D;
    desc.width = size.width;
    desc.height = size.height;
    desc.depth = size.depth;
    desc.format = ogfx::Format::RGBA16_FLOAT;
    desc.usage = ogfx::ImageUsage::Storage | ogfx::ImageUsage::Sampled;

    if (!volume.image.is_valid())
    {
        volume.image = rg.create_resource<ogfx::Image>(desc);
    }
    else
    {
        if (!rg.replace_resource<ogfx::Image>(volume.image, desc))
        {
            throw std::runtime_error("Failed to recreate froxel volume");
        }

        rg.reset_resource_state(volume.image);
    }

    ogfx::ImageViewDesc view{};

    view.image = rg.get_resource(volume.image);
    view.type = ogfx::ImageViewType::View3D;
    view.aspect = ogfx::ImageAspect::Color;

    if (!volume.view.is_valid())
    {
        volume.view = rg.create_resource<ogfx::ImageView>(view);
    }
    else
    {
        if (!rg.replace_resource<ogfx::ImageView>(volume.view, view))
        {
            throw std::runtime_error("Failed to recreate froxel volume view");
        }

        rg.reset_resource_state(volume.view);
    }
}

void VolumetricFogFeature::create_output_resources(orendergraph::RenderGraph& rg)
{
    const ogfx::Image* input = rg.get_resource(m_desc.scene_image);

    ogfx::ImageDesc desc{};
    desc.width = input->width();
    desc.height = input->height();
    desc.format = ogfx::Format::RGBA16_FLOAT;
    desc.usage = ogfx::ImageUsage::Storage | ogfx::ImageUsage::Sampled;
    desc.mip_levels = 1;
    desc.array_layers = 1;
    desc.type = ogfx::ImageType::Image2D;

    if (!m_out_image.is_valid())
    {
        m_out_image = rg.create_resource<ogfx::Image>(desc);
    }
    else if (!rg.replace_resource<ogfx::Image>(m_out_image, desc))
    {
        throw std::runtime_error("Failed to recreate volumetric fog output image");
    }
    else
    {
        rg.reset_resource_state(m_out_image);
    }

    ogfx::ImageViewDesc view{};
    view.image = rg.get_resource(m_out_image);
    view.type = ogfx::ImageViewType::View2D;
    view.aspect = ogfx::ImageAspect::Color;
    view.base_array_layer = 0;
    view.array_layer_count = 1;
    view.base_mip_level = 0;
    view.mip_level_count = 1;

    if (!m_out_image_view.is_valid())
    {
        m_out_image_view = rg.create_resource<ogfx::ImageView>(view);
    }
    else if (!rg.replace_resource<ogfx::ImageView>(m_out_image_view, view))
    {
        throw std::runtime_error("Failed to recreate volumetric fog output view");
    }
    else
    {
        rg.reset_resource_state(m_out_image_view);
    }
}

void VolumetricFogFeature::create_resources(orendergraph::RenderGraph& rg)
{
    create_output_resources(rg);

    ogfx::SamplerDesc sampler{};
    sampler.min_filter = ogfx::Filter::Linear;
    sampler.mag_filter = ogfx::Filter::Linear;
    sampler.mip_filter = ogfx::MipmapFilter::Linear;

    sampler.address_u = ogfx::AddressMode::ClampToEdge;
    sampler.address_v = ogfx::AddressMode::ClampToEdge;
    sampler.address_w = ogfx::AddressMode::ClampToEdge;

    sampler.max_lod = 0.0f;

    m_volume_sampler = rg.create_resource<ogfx::Sampler>(sampler);
}

orendergraph::ResourceWriteDesc VolumetricFogFeature::injection_resource_write() const
{
    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;

    write.write_info.textures = {image_binding(0, m_raw_scattering_volume.view, ogfx::ImageState::Common)};

    return write;
}

orendergraph::ResourceWriteDesc VolumetricFogFeature::temporal_resource_write(uint32_t frame_index,
                                                                              uint32_t volume_index) const
{
    const FroxelVolume& current = m_scattering_volumes[volume_index];
    const FroxelVolume& history = m_scattering_volumes[volume_index ^ 1u];

    orendergraph::BufferBinding history_data{};
    history_data.binding = 4;
    history_data.buffer = m_frame_resources[frame_index].history_data;
    history_data.offset = 0;
    history_data.range = sizeof(GpuVolumetricHistoryData);

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = temporal_set_index(frame_index, volume_index);

    write.write_info.textures = {image_binding(0, m_raw_scattering_volume.view, ogfx::ImageState::ShaderRead),
                                 image_binding(1, history.view, ogfx::ImageState::ShaderRead),
                                 image_binding(2, current.view, ogfx::ImageState::Common)};

    write.write_info.samplers = {sampler_binding(3, m_volume_sampler)};

    write.write_info.buffers = {history_data};

    return write;
}

orendergraph::ResourceWriteDesc VolumetricFogFeature::integration_resource_write(uint32_t volume_index) const
{
    const FroxelVolume& scattering = m_scattering_volumes[volume_index];

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = volume_index;
    write.write_info.textures = {image_binding(0, scattering.view, ogfx::ImageState::ShaderRead),
                                 image_binding(1, m_integrated_volume.view, ogfx::ImageState::Common)};

    write.write_info.samplers = {sampler_binding(2, m_volume_sampler)};

    return write;
}

orendergraph::ResourceWriteDesc VolumetricFogFeature::composition_resource_write() const
{
    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;

    write.write_info.textures = {image_binding(0, m_desc.scene_image_view, ogfx::ImageState::ShaderRead),
                                 image_binding(1, m_desc.depth_image_view, ogfx::ImageState::ShaderRead),
                                 image_binding(2, m_integrated_volume.view, ogfx::ImageState::ShaderRead),
                                 image_binding(3, m_out_image_view, ogfx::ImageState::Common)};

    write.write_info.samplers = {sampler_binding(4, m_volume_sampler)};

    return write;
}

void VolumetricFogFeature::describe_injection_pipeline(orendergraph::RenderGraph& rg,
                                                       orendergraph::ComputeContext::Desc& desc)
{
    rg.write(m_raw_scattering_volume.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

    const std::filesystem::path shader_path =
        std::filesystem::path("shaders") / ("volumetric/froxel_injection.comp." OGRAPHICS_SHADER_FORMAT);

    desc.compute_shader_desc = compute_shader(shader_path);

    // Set 0: Raw scattering volume
    ogfx::ResourceSetLayoutDesc local{};
    local.bindings = {resource_binding(0, ogfx::ResourceType::StorageTexture)};

    desc.resource_set_layouts_desc.push_back(local);

    // Set 1: shared light buffers
    desc.resource_set_layouts_desc.push_back(m_desc.lights.resource_set_layout_desc());

    // Set 2: shared shadow metadata
    desc.resource_set_layouts_desc.push_back(m_desc.shadows.shadow_data_layout_desc());

    // Set 3: shared atlas pages
    desc.resource_set_layouts_desc.push_back(m_desc.shadows.atlas_layout_desc());

    describe_inline_constants(desc, sizeof(FroxelInjectionConstants));

    // Allocate only the local resource sets
    orendergraph::ResourceSetDesc set{};
    set.resource_set_layout_idx = 0;

    desc.resource_sets_desc.push_back(set);
    desc.resource_writes_desc.push_back(injection_resource_write());

    desc.group_count_x = divide_round_up(m_grid_size.width, injection_workgroup_size);
    desc.group_count_y = divide_round_up(m_grid_size.height, injection_workgroup_size);
    desc.group_count_z = divide_round_up(m_grid_size.depth, injection_workgroup_size);
}

void VolumetricFogFeature::execute_injection(ogfx::CommandBuffer& cmd)
{
    if (!m_desc.settings.enabled)
        return;

    const uint32_t frame_index = m_desc.graphics.current_frame();

    const auto& ctx = m_injection_node->context();
    const auto& desc = m_injection_node->descriptor();

    // Local scattering volume
    bind_set(cmd, ctx, 0, ctx.resource_sets[0]);

    // Shared GPU scene lighting resources
    bind_set(cmd, ctx, 1, m_desc.lights.resource_set(frame_index));
    bind_set(cmd, ctx, 2, m_desc.shadows.shadow_data_set(frame_index));
    bind_set(cmd, ctx, 3, m_desc.shadows.atlas_set(frame_index));

    const GpuLightCounts counts = m_desc.lights.light_counts(frame_index);
    const auto& medium = m_desc.settings.medium;

    FroxelInjectionConstants constants{};
    constants.camera = make_camera_constants(m_desc);
    constants.medium = Vector4(medium.scattering_albedo, medium.anisotropy);
    constants.directional_light_count = counts.directional_light_count;
    constants.point_light_count = counts.point_light_count;
    constants.spot_light_count = counts.spot_light_count;
    constants.extinction = medium.extinction;
    constants.base_height = medium.base_height;
    constants.height_falloff = medium.height_falloff;
    constants.jitter_strength = m_desc.settings.sampling.jitter_strength;
    constants.frame_index = m_frame_index++;
    const auto& lighting = m_desc.settings.lighting;
    constants.lighting = Vector4(lighting.punctual_attenuation_scale, lighting.spot_cone_filter_scale,
                                 lighting.spot_cone_filter_start, lighting.spot_cone_filter_end);
    constants.spot_cone_axial_samples = lighting.spot_cone_axial_samples;
    constants.spot_cone_angular_samples = lighting.spot_cone_angular_samples;

    const CameraData camera = m_desc.cameras.get_camera_data(m_desc.camera, m_desc.camera_type);
    m_current_camera = make_history_data(constants.camera, camera.view_projection);

    push_constants(cmd, ctx, constants);

    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
}

void VolumetricFogFeature::add_injection_node(orendergraph::RenderGraph& rg)
{
    m_injection_node = rg.add_node<orendergraph::ComputeContext>(
        "Froxel Injection", [this](orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc)
        { describe_injection_pipeline(rg, desc); });

    m_injection_node->set_execute([this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                         orendergraph::RenderGraphNode<orendergraph::ComputeContext>&)
                                  { execute_injection(cmd); });
}

void VolumetricFogFeature::describe_temporal_pipeline(orendergraph::RenderGraph& rg,
                                                      orendergraph::ComputeContext::Desc& desc)
{
    rg.read(m_raw_scattering_volume.image, ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Color});

    const std::filesystem::path shader_path =
        std::filesystem::path("shaders") / ("volumetric/froxel_temporal.comp." OGRAPHICS_SHADER_FORMAT);

    desc.compute_shader_desc = compute_shader(shader_path);

    ogfx::ResourceSetLayoutDesc local{};
    local.bindings = {resource_binding(0, ogfx::ResourceType::SampledTexture),
                      resource_binding(1, ogfx::ResourceType::SampledTexture),
                      resource_binding(2, ogfx::ResourceType::StorageTexture),
                      resource_binding(3, ogfx::ResourceType::Sampler),
                      resource_binding(4, ogfx::ResourceType::StorageBuffer)};

    desc.resource_set_layouts_desc.push_back(local);

    describe_inline_constants(desc, sizeof(FroxelTemporalConstants));

    for (uint32_t frame_index = 0; frame_index < m_frame_resources.size(); ++frame_index)
    {
        for (uint32_t volume_index = 0; volume_index < scattering_volume_count; ++volume_index)
        {
            orendergraph::ResourceSetDesc set{};
            set.resource_set_layout_idx = 0;

            desc.resource_sets_desc.push_back(set);
            desc.resource_writes_desc.push_back(temporal_resource_write(frame_index, volume_index));
        }
    }

    desc.group_count_x = divide_round_up(m_grid_size.width, temporal_workgroup_size);
    desc.group_count_y = divide_round_up(m_grid_size.height, temporal_workgroup_size);
    desc.group_count_z = divide_round_up(m_grid_size.depth, temporal_workgroup_size);
}

void VolumetricFogFeature::execute_temporal(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    if (!m_desc.settings.enabled)
        return;

    const uint32_t frame_index = m_desc.graphics.current_frame();

    const auto& ctx = m_temporal_node->context();
    const auto& desc = m_temporal_node->descriptor();

    update_history_data(rg);
    prepare_scattering_volumes(rg, cmd);

    bind_set(cmd, ctx, 0, ctx.resource_sets[temporal_set_index(frame_index, m_current_volume_index)]);

    const auto& settings = m_desc.settings.temporal;

    FroxelTemporalConstants constants{};
    constants.camera = make_camera_constants(m_desc);
    constants.variance_gamma = settings.variance_gamma;
    constants.absolute_uncertainty = settings.absolute_uncertainty;
    constants.relative_uncertainty = settings.relative_uncertainty;
    constants.variance_clipping_enabled = settings.variance_clipping_enabled ? 1u : 0u;

    push_constants(cmd, ctx, constants);

    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});

    finish_temporal_reconstruction(rg, cmd);
}

void VolumetricFogFeature::add_temporal_node(orendergraph::RenderGraph& rg)
{
    m_temporal_node = rg.add_node<orendergraph::ComputeContext>(
        "Froxel Temporal Reconstruction",
        [this](orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc)
        { describe_temporal_pipeline(rg, desc); });

    m_temporal_node->set_execute([this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                        orendergraph::RenderGraphNode<orendergraph::ComputeContext>&)
                                 { execute_temporal(rg, cmd); });
}

void VolumetricFogFeature::describe_integration_pipeline(orendergraph::RenderGraph& rg,
                                                         orendergraph::ComputeContext::Desc& desc)
{
    rg.write(m_integrated_volume.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

    const std::filesystem::path shader_path =
        std::filesystem::path("shaders") / ("volumetric/froxel_integration.comp." OGRAPHICS_SHADER_FORMAT);

    desc.compute_shader_desc = compute_shader(shader_path);

    ogfx::ResourceSetLayoutDesc local{};
    local.bindings = {resource_binding(0, ogfx::ResourceType::SampledTexture),
                      resource_binding(1, ogfx::ResourceType::StorageTexture),
                      resource_binding(2, ogfx::ResourceType::Sampler)};

    desc.resource_set_layouts_desc.push_back(local);

    describe_inline_constants(desc, sizeof(FroxelIntegrationConstants));

    for (uint32_t volume_index = 0; volume_index < scattering_volume_count; ++volume_index)
    {
        orendergraph::ResourceSetDesc set{};
        set.resource_set_layout_idx = 0;
        desc.resource_sets_desc.push_back(set);
        desc.resource_writes_desc.push_back(integration_resource_write(volume_index));
    }

    desc.group_count_x = divide_round_up(m_grid_size.width, integration_workgroup_size);
    desc.group_count_y = divide_round_up(m_grid_size.height, integration_workgroup_size);
    desc.group_count_z = 1;
}

void VolumetricFogFeature::execute_integration(ogfx::CommandBuffer& cmd)
{
    if (!m_desc.settings.enabled)
        return;

    const auto& ctx = m_integration_node->context();
    const auto& desc = m_integration_node->descriptor();

    bind_set(cmd, ctx, 0, ctx.resource_sets[m_current_volume_index]);

    FroxelIntegrationConstants constants{};
    constants.camera = make_camera_constants(m_desc);
    const auto& spatial_filter = m_desc.settings.spatial_filter;
    constants.filtering = Vector4(spatial_filter.strength, spatial_filter.axis_scale.x, spatial_filter.axis_scale.y,
                                  spatial_filter.axis_scale.z);

    push_constants(cmd, ctx, constants);

    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
}

void VolumetricFogFeature::add_integration_node(orendergraph::RenderGraph& rg)
{
    m_integration_node = rg.add_node<orendergraph::ComputeContext>(
        "Froxel Integration", [this](orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc)
        { describe_integration_pipeline(rg, desc); });

    m_integration_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                                           orendergraph::RenderGraphNode<orendergraph::ComputeContext>&)
                                    { execute_integration(cmd); });
}

void VolumetricFogFeature::describe_composition_pipeline(orendergraph::RenderGraph& rg,
                                                         orendergraph::ComputeContext::Desc& desc)
{
    rg.read(m_desc.scene_image, ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Color});
    rg.read(m_desc.depth_image, ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Depth});
    rg.read(m_integrated_volume.image, ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Color});

    rg.write(m_out_image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

    const std::filesystem::path shader_path =
        std::filesystem::path("shaders") / ("volumetric/fog_composition.comp." OGRAPHICS_SHADER_FORMAT);

    desc.compute_shader_desc = compute_shader(shader_path);

    ogfx::ResourceSetLayoutDesc local{};
    local.bindings = {resource_binding(0, ogfx::ResourceType::SampledTexture),
                      resource_binding(1, ogfx::ResourceType::SampledTexture),
                      resource_binding(2, ogfx::ResourceType::SampledTexture),
                      resource_binding(3, ogfx::ResourceType::StorageTexture),
                      resource_binding(4, ogfx::ResourceType::Sampler)};

    desc.resource_set_layouts_desc.push_back(local);

    describe_inline_constants(desc, sizeof(FogCompositionConstants));

    orendergraph::ResourceSetDesc set{};
    set.resource_set_layout_idx = 0;
    desc.resource_sets_desc.push_back(set);
    desc.resource_writes_desc.push_back(composition_resource_write());

    const ogfx::Image* output = rg.get_resource(m_out_image);

    desc.group_count_x = divide_round_up(output->width(), composition_workgroup_size);
    desc.group_count_y = divide_round_up(output->height(), composition_workgroup_size);
    desc.group_count_z = 1;
}

void VolumetricFogFeature::execute_composition(ogfx::CommandBuffer& cmd)
{
    const auto& ctx = m_composition_node->context();
    const auto& desc = m_composition_node->descriptor();

    bind_set(cmd, ctx, 0, ctx.resource_sets[0]);

    FogCompositionConstants constants{};
    constants.enabled = m_desc.settings.enabled ? 1u : 0u;
    if (m_desc.settings.enabled)
        constants.camera = make_camera_constants(m_desc);

    push_constants(cmd, ctx, constants);

    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
}

void VolumetricFogFeature::add_composition_node(orendergraph::RenderGraph& rg)
{
    m_composition_node = rg.add_node<orendergraph::ComputeContext>(
        "Volumetric Fog Composition", [this](orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc)
        { describe_composition_pipeline(rg, desc); });

    m_composition_node->set_execute(
        [this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::ComputeContext>&)
        {
            execute_composition(cmd);
            if (m_desc.settings.enabled)
                advance_history();
        });
}

void VolumetricFogFeature::add_nodes(orendergraph::RenderGraph& rg)
{
    add_injection_node(rg);
    add_temporal_node(rg);
    add_integration_node(rg);
    add_composition_node(rg);

    rg.add_explicit_dependency(m_temporal_node, m_integration_node);
}

void VolumetricFogFeature::update_resource_sets(orendergraph::RenderGraph& rg)
{
    auto update_node = [&rg](auto* node, const orendergraph::ResourceWriteDesc& write)
    {
        node->descriptor().resource_writes_desc[write.resource_set_idx] = write;
        node->context().update_resource_set(rg, write);
    };

    update_node(m_injection_node, injection_resource_write());

    for (uint32_t frame_index = 0; frame_index < m_frame_resources.size(); ++frame_index)
    {
        for (uint32_t volume_index = 0; volume_index < scattering_volume_count; ++volume_index)
            update_node(m_temporal_node, temporal_resource_write(frame_index, volume_index));
    }

    for (uint32_t volume_index = 0; volume_index < scattering_volume_count; ++volume_index)
        update_node(m_integration_node, integration_resource_write(volume_index));

    update_node(m_composition_node, composition_resource_write());
}

void VolumetricFogFeature::update_dispatch_dimensions()
{
    auto& injection = m_injection_node->descriptor();
    injection.group_count_x = divide_round_up(m_grid_size.width, injection_workgroup_size);
    injection.group_count_y = divide_round_up(m_grid_size.height, injection_workgroup_size);
    injection.group_count_z = divide_round_up(m_grid_size.depth, injection_workgroup_size);

    auto& integration = m_integration_node->descriptor();
    integration.group_count_x = divide_round_up(m_grid_size.width, integration_workgroup_size);
    integration.group_count_y = divide_round_up(m_grid_size.height, integration_workgroup_size);
    integration.group_count_z = 1;

    auto& temporal = m_temporal_node->descriptor();
    temporal.group_count_x = divide_round_up(m_grid_size.width, temporal_workgroup_size);
    temporal.group_count_y = divide_round_up(m_grid_size.height, temporal_workgroup_size);
    temporal.group_count_z = divide_round_up(m_grid_size.depth, temporal_workgroup_size);

    const ogfx::Swapchain& swapchain = m_desc.graphics.swapchain();

    auto& composition = m_composition_node->descriptor();
    composition.group_count_x = divide_round_up(swapchain.width(), composition_workgroup_size);
    composition.group_count_y = divide_round_up(swapchain.height(), composition_workgroup_size);
    composition.group_count_z = 1;
}

void VolumetricFogFeature::prepare_scattering_volumes(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    ogfx::Image* current = rg.get_resource(scattering_volume().image);
    ogfx::Image* history = rg.get_resource(history_volume().image);

    if (!m_scattering_volumes_initialized)
    {
        transition_image(cmd, history, ogfx::ImageState::Undefined, ogfx::ImageState::ShaderRead);
        transition_image(cmd, current, ogfx::ImageState::Undefined, ogfx::ImageState::Common);

        m_scattering_volumes_initialized = true;
        return;
    }

    transition_image(cmd, current, ogfx::ImageState::ShaderRead, ogfx::ImageState::Common);
}

void VolumetricFogFeature::finish_temporal_reconstruction(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    ogfx::Image* current = rg.get_resource(scattering_volume().image);

    transition_image(cmd, current, ogfx::ImageState::Common, ogfx::ImageState::ShaderRead);
}

} // namespace omega
