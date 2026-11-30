#include <omega/graphics/pipelines/raster_pipeline/features/pbr_opaque_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/shadow_map_gen.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/node_context/raster_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/resource_allocator.hpp>
#include <ogfx/swapchain.hpp>

#include <omega/camera/camera_system.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/matrix_transform.hpp>
#include <omega/core/math/vector3.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega/graphics/graphics_system.hpp>
#include <omega/graphics/resources/gpu_light_data.hpp>
#include <omega/graphics/resources/gpu_shadow_atlas_data.hpp>
#include <omega/loader/loader.hpp>
#include <omega/material/material_system.hpp>
#include <omega/mesh/gpu_mesh_system.hpp>
#include <omega/mesh/vertex.hpp>
#include <omega/texture/gpu_texture_system.hpp>
#include <omega/transform/transform_system.hpp>

#include <algorithm>
#include <array>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace omega
{
namespace
{
constexpr uint32_t material_texture_count = 5;

std::array<TextureHandle, material_texture_count> get_material_textures(const PbrOpaqueMaterial& m)
{
    return {m.base_color_texture, m.metallic_roughness_texture, m.normal_texture, m.occlusion_texture, m.emissive_texture};
}

constexpr uint32_t shadow_type_index(ShadowMapType type)
{
    return static_cast<uint32_t>(type);
}

struct DrawConstants
{
    Matrix4 model;
    Matrix4 view_projection;
};

struct LightingConstants
{
    uint32_t directional_light_count = 0;
    uint32_t point_light_count = 0;
    uint32_t spot_light_count = 0;
    uint32_t padding = 0;
};

struct MaterialConstants
{
    Vector4 factors;
    Vector4 base_color;
    Vector4 emissive;
    uint32_t texture_flags = 0;
    uint32_t padding0 = 0;
    uint32_t padding1 = 0;
    uint32_t padding2 = 0;
};

struct CameraConstants
{
    Vector4 position;
    Vector4 forward;
};

constexpr uint32_t has_base_color = 1u << 0;
constexpr uint32_t has_metallic_roughness = 1u << 1;
constexpr uint32_t has_normal = 1u << 2;
constexpr uint32_t has_occlusion = 1u << 3;
constexpr uint32_t has_emissive = 1u << 4;

orendergraph::BufferBinding buffer_binding(uint32_t binding, const DynamicBuffer& buffer)
{
    orendergraph::BufferBinding result{};
    result.binding = binding;
    result.buffer = buffer.get_handle();
    result.offset = 0;
    result.range = buffer.get_capacity();
    return result;
}

orendergraph::ResourceWriteDesc single_buffer_write(uint32_t set_index, const orendergraph::BufferBinding& binding)
{
    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = set_index;
    write.write_info.buffers = {binding};
    return write;
}

template <typename T>
void upload_modified_records(orendergraph::RenderGraph& rg, orendergraph::RasterContext& ctx, DynamicBuffer& buffer,
                             orendergraph::ResourceWriteDesc& descriptor, const std::vector<T>& records,
                             std::vector<uint32_t>& dirty)
{
    if (records.empty())
        return;

    const auto previous_handle = buffer.get_handle();
    const uint64_t previous_capacity = buffer.get_capacity();
    const uint64_t required_size = records.size() * sizeof(T);
    if (!buffer.ensure_capacity(rg, required_size))
        throw std::runtime_error("Unable to grow shadow metadata buffer");

    const bool reallocated = previous_handle != buffer.get_handle() || previous_capacity != buffer.get_capacity();

    auto write_range = [&](uint32_t first, uint32_t count)
    {
        ogfx::BufferWriteInfo write{};
        write.offset = uint64_t(first) * sizeof(T);
        write.size = uint64_t(count) * sizeof(T);
        write.data = records.data() + first;

        rg.get_resource(buffer.get_handle())->write(write);
    };

    if (reallocated)
    {
        write_range(0, static_cast<uint32_t>(records.size()));

        descriptor.write_info.buffers[0].buffer = buffer.get_handle();
        descriptor.write_info.buffers[0].range = buffer.get_capacity();

        ctx.update_resource_set(rg, descriptor);
        return;
    }

    if (dirty.empty())
        return;

    std::sort(dirty.begin(), dirty.end());
    dirty.erase(std::unique(dirty.begin(), dirty.end()), dirty.end());

    uint32_t first = dirty.front();
    uint32_t previous = first;
    for (size_t i = 1; i < dirty.size(); ++i)
    {
        const uint32_t current = dirty[i];
        if (current == previous + 1)
        {
            previous = current;
            continue;
        }

        write_range(first, previous - first + 1);
        first = previous = current;
    }

    write_range(first, previous - first + 1);
}

template <typename T> 
Vector4 projection_parameters_if_available(const T& old_gpu)
{
    if constexpr (requires { old_gpu.projection_parameters; })
        return old_gpu.projection_parameters;
    else
        return Vector4(0.0f);
}

orendergraph::ImageBinding atlas_binding(uint32_t index, orendergraph::ResourceHandle<ogfx::ImageView> view)
{
    orendergraph::ImageBinding result{};
    result.binding = 0;
    result.array_element = index;
    result.image_view = view;
    result.image_state = ogfx::ImageState::ShaderRead;
    return result;
}

void bind_set(ogfx::CommandBuffer& cmd, orendergraph::RasterContext& ctx, uint32_t set_index, uint32_t physical_index)
{
    ogfx::ResourceSetBindInfo binding{};
    binding.layout = ctx.pipeline_layout;
    binding.pipeline_type = ogfx::PipelineType::Graphics;
    binding.set_index = set_index;
    binding.resource_set = ctx.resource_sets[physical_index];
    cmd.bind_resource_set(binding);
}

} // namespace

PbrOpaqueRenderFeature::PbrOpaqueRenderFeature(const PbrOpaqueRenderFeatureDesc& desc)
    : m_desc(desc), m_renderable_events(desc.graphics.max_frames_in_flight()),
      m_directional_light_events(desc.graphics.max_frames_in_flight()),
      m_point_light_events(desc.graphics.max_frames_in_flight()),
      m_spot_light_events(desc.graphics.max_frames_in_flight())
{
}

void PbrOpaqueRenderFeature::validate_shadow_limits(orendergraph::RenderGraph& rg)
{
    const auto& limits = rg.device().resource_limits();
    if (limits.max_bound_resource_sets < 6)
        throw std::runtime_error("PBR atlas shadows require six descriptor sets");

    // Material set 1 contains 5 textures. IBL set 3 contains 3
    constexpr uint32_t fixed_sampled_images = 8;
    const uint32_t total = std::min(limits.max_per_stage_sampled_images, limits.max_resource_set_sampled_images);
    const uint32_t requested = m_desc.shadows.atlas_settings().max_atlases;
    if (requested == 0 || total < fixed_sampled_images || requested > total - fixed_sampled_images)
    {
        throw std::runtime_error("PBR atlas page count exceeds sampled-image descriptor limits");
    }
    m_max_atlas_descriptors = requested;
}

void PbrOpaqueRenderFeature::create_frame_resources(orendergraph::RenderGraph& rg)
{
    const uint32_t count = m_desc.graphics.max_frames_in_flight();
    m_frame_resources.reserve(count);

    auto make_buffer = [&rg](DynamicBuffer& buffer, uint64_t initial_size)
    {
        ogfx::BufferDesc desc{};
        desc.size = initial_size;
        desc.usage = ogfx::BufferUsage::Storage;
        desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;
        if (!buffer.create(rg, desc))
            throw std::runtime_error("PBR: Failed to create GPU shadow buffer");
    };

    for (uint32_t i = 0; i < count; ++i)
    {
        m_frame_resources.emplace_back(m_desc.components);
        FrameResources& frame = m_frame_resources.back();

        frame.directional_lights.create(rg);
        frame.point_lights.create(rg);
        frame.spot_lights.create(rg);

        for (DynamicBuffer* b : {&frame.directional_shadows, &frame.spot_shadows, &frame.point_shadows})
            make_buffer(*b, sizeof(GpuAtlasShadowHeader));

        make_buffer(frame.shadow_views, sizeof(GpuAtlasShadowView));
        for (DynamicBuffer* b :
             {&frame.directional_shadow_lookup, &frame.spot_shadow_lookup, &frame.point_shadow_lookup})
            make_buffer(*b, sizeof(GpuAtlasShadowLookup));

        const GpuAtlasShadowLookup invalid{};
        for (DynamicBuffer* b :
             {&frame.directional_shadow_lookup, &frame.spot_shadow_lookup, &frame.point_shadow_lookup})
        {
            ogfx::BufferWriteInfo write{};
            write.data = &invalid;
            write.size = sizeof(invalid);
            rg.get_resource(b->get_handle())->write(write);
        }

        frame.atlas_bindings.resize(m_max_atlas_descriptors);
    }
}

void PbrOpaqueRenderFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();
    validate_shadow_limits(rg);
    create_frame_resources(rg);
    create_resources(rg);
    m_default_material = m_desc.graphics.materials().create(PbrOpaqueMaterial{});
    add_node(rg);
}

void PbrOpaqueRenderFeature::set_camera(Entity camera, CameraType camera_type)
{
    m_desc.camera = camera;
    m_desc.camera_type = camera_type;
    m_desc.shadows.set_camera(camera);
}

void PbrOpaqueRenderFeature::create_output_resources(orendergraph::RenderGraph& rg)
{
    ogfx::Swapchain& swapchain = m_desc.graphics.swapchain();
    {
        ogfx::ImageDesc desc{};
        desc.width = swapchain.width();
        desc.height = swapchain.height();
        desc.format = ogfx::Format::RGBA16_FLOAT;
        desc.usage = ogfx::ImageUsage::ColorAttachment | ogfx::ImageUsage::Sampled | ogfx::ImageUsage::TransferSrc;

        if (!m_out_image.is_valid())
            m_out_image = rg.create_resource<ogfx::Image>(desc);
        else if (!rg.replace_resource<ogfx::Image>(m_out_image, desc))
            throw std::runtime_error("Failed to recreate PBR output image");
        else
            rg.reset_resource_state(m_out_image);

        ogfx::ImageViewDesc view{};
        view.image = rg.get_resource(m_out_image);
        view.aspect = ogfx::ImageAspect::Color;
        if (!m_out_image_view.is_valid())
            m_out_image_view = rg.create_resource<ogfx::ImageView>(view);
        else if (!rg.replace_resource<ogfx::ImageView>(m_out_image_view, view))
            throw std::runtime_error("Failed to recreate PBR output view");
        else
            rg.reset_resource_state(m_out_image_view);
    }
    {
        ogfx::ImageDesc desc{};
        desc.width = swapchain.width();
        desc.height = swapchain.height();
        desc.format = ogfx::Format::D32_FLOAT;
        desc.usage = ogfx::ImageUsage::DepthStencil;

        if (!m_depth_image.is_valid())
            m_depth_image = rg.create_resource<ogfx::Image>(desc);
        else if (!rg.replace_resource<ogfx::Image>(m_depth_image, desc))
            throw std::runtime_error("Failed to recreate PBR depth image");
        else
            rg.reset_resource_state(m_depth_image);

        ogfx::ImageViewDesc view{};
        view.image = rg.get_resource(m_depth_image);
        view.aspect = ogfx::ImageAspect::Depth;
        if (!m_depth_image_view.is_valid())
            m_depth_image_view = rg.create_resource<ogfx::ImageView>(view);
        else if (!rg.replace_resource<ogfx::ImageView>(m_depth_image_view, view))
            throw std::runtime_error("Failed to recreate PBR depth view");
        else
            rg.reset_resource_state(m_depth_image_view);
    }
}

void PbrOpaqueRenderFeature::create_resources(orendergraph::RenderGraph& rg)
{
    create_output_resources(rg);

    m_sampler = rg.create_resource<ogfx::Sampler>(ogfx::SamplerDesc{});

    ogfx::SamplerDesc environment{};
    environment.min_filter = ogfx::Filter::Linear;
    environment.mag_filter = ogfx::Filter::Linear;
    environment.mip_filter = ogfx::MipmapFilter::Linear;
    environment.address_u = ogfx::AddressMode::ClampToEdge;
    environment.address_v = ogfx::AddressMode::ClampToEdge;
    environment.address_w = ogfx::AddressMode::ClampToEdge;
    m_environment_sampler = rg.create_resource<ogfx::Sampler>(environment);

    ogfx::SamplerDesc lut = environment;
    m_brdf_lut_sampler = rg.create_resource<ogfx::Sampler>(lut);

    ogfx::SamplerDesc compare = environment;
    compare.compare_enable = true;
    compare.compare_op = ogfx::CompareOp::LessOrEqual;
    m_shadow_sampler = rg.create_resource<ogfx::Sampler>(compare);

    ogfx::SamplerDesc raw = environment;
    raw.min_filter = ogfx::Filter::Nearest;
    raw.mag_filter = ogfx::Filter::Nearest;
    raw.compare_enable = false;
    m_shadow_depth_sampler = rg.create_resource<ogfx::Sampler>(raw);
}

void PbrOpaqueRenderFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();
    create_output_resources(rg);

    ogfx::Swapchain& swapchain = m_desc.graphics.swapchain();
    auto& raster = m_pbr_node->context();
    auto& desc = m_pbr_node->descriptor();

    ogfx::FramebufferDesc framebuffer{};
    framebuffer.attachments = {rg.get_resource(m_out_image_view), rg.get_resource(m_depth_image_view)};
    framebuffer.width = swapchain.width();
    framebuffer.height = swapchain.height();
    desc.framebuffers_desc = {framebuffer};
    raster.create_framebuffers(rg, desc);

    ogfx::Viewport viewport{};
    viewport.width = static_cast<float>(swapchain.width());
    viewport.height = static_cast<float>(swapchain.height());
    viewport.max_depth = 1.0f;
    desc.viewport.viewports = {viewport};

    ogfx::Scissor scissor{};
    scissor.width = swapchain.width();
    scissor.height = swapchain.height();
    desc.viewport.scissors = {scissor};

    raster.create_pipeline(rg, desc);
    desc.width = swapchain.width();
    desc.height = swapchain.height();
}

void PbrOpaqueRenderFeature::describe_resource_layouts(orendergraph::RasterContext::Desc& desc)
{
    // set 0: light buffers
    ogfx::ResourceSetLayoutDesc lights{};
    for (uint32_t binding = 0; binding < 3; ++binding)
    {
        ogfx::ResourceBindingDesc b{};
        b.binding = binding;
        b.type = ogfx::ResourceType::StorageBuffer;
        b.stages = ogfx::ShaderStageFlags::Fragment;
        lights.bindings.push_back(b);
    }
    desc.resource_set_layouts_desc.push_back(lights);

    // set 1: 5 material textures
    ogfx::ResourceSetLayoutDesc materials{};
    for (uint32_t binding = 0; binding < material_texture_count; ++binding)
    {
        ogfx::ResourceBindingDesc b{};
        b.binding = binding;
        b.type = ogfx::ResourceType::SampledTexture;
        b.stages = ogfx::ShaderStageFlags::Fragment;
        materials.bindings.push_back(b);
    }
    desc.resource_set_layouts_desc.push_back(materials);

    // set 2: material sampler
    ogfx::ResourceSetLayoutDesc sampler{};
    ogfx::ResourceBindingDesc sb{};
    sb.binding = 0;
    sb.type = ogfx::ResourceType::Sampler;
    sb.stages = ogfx::ShaderStageFlags::Fragment;
    sampler.bindings.push_back(sb);
    desc.resource_set_layouts_desc.push_back(sampler);

    // set 3: IBL
    ogfx::ResourceSetLayoutDesc ibl{};
    for (uint32_t binding = 0; binding < 5; ++binding)
    {
        ogfx::ResourceBindingDesc b{};
        b.binding = binding;
        b.type = (binding == 1 || binding == 3) ? ogfx::ResourceType::Sampler : ogfx::ResourceType::SampledTexture;
        b.stages = ogfx::ShaderStageFlags::Fragment;
        ibl.bindings.push_back(b);
    }
    desc.resource_set_layouts_desc.push_back(ibl);

    // set 4: three identical shadow header arrays, three light-to-shadow
    // lookups, two samplers, and ONE shared atlas shadow-view array
    ogfx::ResourceSetLayoutDesc shadow{};
    for (uint32_t binding = 0; binding <= 8; ++binding)
    {
        ogfx::ResourceBindingDesc b{};
        b.binding = binding;
        b.type = (binding == 6 || binding == 7) ? ogfx::ResourceType::Sampler : ogfx::ResourceType::StorageBuffer;
        b.stages = ogfx::ShaderStageFlags::Fragment;
        shadow.bindings.push_back(b);
    }
    desc.resource_set_layouts_desc.push_back(shadow);

    // set 5: all physical atlas pages
    // Fixed count avoids replacing descriptor sets as pages are added
    ogfx::ResourceSetLayoutDesc atlases{};
    ogfx::ResourceBindingDesc pages{};
    pages.binding = 0;
    pages.type = ogfx::ResourceType::SampledTexture;
    pages.array_count = m_max_atlas_descriptors;
    pages.stages = ogfx::ShaderStageFlags::Fragment;
    atlases.bindings.push_back(pages);
    desc.resource_set_layouts_desc.push_back(atlases);
}

void PbrOpaqueRenderFeature::describe_resource_sets(orendergraph::RenderGraph& rg,
                                                    orendergraph::RasterContext::Desc& desc)
{
    uint32_t index = 0;

    // Set 0: one light descriptor set per frame
    for (FrameResources& frame : m_frame_resources)
    {
        orendergraph::ResourceSetDesc set{};
        set.resource_set_layout_idx = 0;
        desc.resource_sets_desc.push_back(set);
        const uint32_t set_index = index++;

        const auto directional = buffer_binding(0, frame.directional_lights.get_buffer());
        const auto point = buffer_binding(1, frame.point_lights.get_buffer());
        const auto spot = buffer_binding(2, frame.spot_lights.get_buffer());
        frame.directional_light_write = single_buffer_write(set_index, directional);
        frame.point_light_write = single_buffer_write(set_index, point);
        frame.spot_light_write = single_buffer_write(set_index, spot);

        orendergraph::ResourceWriteDesc initial{};
        initial.resource_set_idx = set_index;
        initial.write_info.buffers = {directional, point, spot};
        desc.resource_writes_desc.push_back(initial);
    }

    // Set 2: global material sampler
    {
        orendergraph::ResourceSetDesc set{};
        set.resource_set_layout_idx = 2;
        desc.resource_sets_desc.push_back(set);

        orendergraph::SamplerBinding binding{};
        binding.binding = 0;
        binding.sampler = m_sampler;

        orendergraph::ResourceWriteDesc write{};
        write.resource_set_idx = index++;
        write.write_info.samplers = {binding};
        desc.resource_writes_desc.push_back(write);
    }

    // Set 3: global environment resources
    {
        orendergraph::ResourceSetDesc set{};
        set.resource_set_layout_idx = 3;
        desc.resource_sets_desc.push_back(set);

        orendergraph::ResourceWriteDesc write{};
        write.resource_set_idx = index++;
        auto ibl_image = [](uint32_t binding, auto view)
        {
            orendergraph::ImageBinding result{};
            result.binding = binding;
            result.image_view = view;
            result.image_state = ogfx::ImageState::ShaderRead;
            return result;
        };

        write.write_info.textures = {ibl_image(0, m_desc.environment_map_view), 
                                     ibl_image(2, m_desc.brdf_lut_view),
                                     ibl_image(4, m_desc.irradiance_map_view)};

        orendergraph::SamplerBinding env{};
        env.binding = 1;
        env.sampler = m_environment_sampler;

        orendergraph::SamplerBinding lut{};
        lut.binding = 3;
        lut.sampler = m_brdf_lut_sampler;

        write.write_info.samplers = {env, lut};

        desc.resource_writes_desc.push_back(write);
    }

    const auto fallback = m_desc.shadows.fallback_view(ShadowMapType::Directional);
    if (!fallback.is_valid())
        throw std::runtime_error("ShadowMapGen must be built before PBR Opaque");

    for (FrameResources& frame : m_frame_resources)
    {
        // Set 4: per-frame shadow metadata
        orendergraph::ResourceSetDesc data_set{};
        data_set.resource_set_layout_idx = 4;
        desc.resource_sets_desc.push_back(data_set);
        frame.shadow_data_set_index = index++;

        const auto directional = buffer_binding(0, frame.directional_shadows);
        const auto spot = buffer_binding(1, frame.spot_shadows);
        const auto point = buffer_binding(2, frame.point_shadows);
        const auto directional_lookup = buffer_binding(3, frame.directional_shadow_lookup);
        const auto spot_lookup = buffer_binding(4, frame.spot_shadow_lookup);
        const auto point_lookup = buffer_binding(5, frame.point_shadow_lookup);
        const auto views = buffer_binding(8, frame.shadow_views);

        frame.directional_shadow_write = single_buffer_write(frame.shadow_data_set_index, directional);
        frame.spot_shadow_write = single_buffer_write(frame.shadow_data_set_index, spot);
        frame.point_shadow_write = single_buffer_write(frame.shadow_data_set_index, point);
        frame.directional_lookup_write = single_buffer_write(frame.shadow_data_set_index, directional_lookup);
        frame.spot_lookup_write = single_buffer_write(frame.shadow_data_set_index, spot_lookup);
        frame.point_lookup_write = single_buffer_write(frame.shadow_data_set_index, point_lookup);
        frame.shadow_views_write = single_buffer_write(frame.shadow_data_set_index, views);

        orendergraph::SamplerBinding comparison_sampler{};
        comparison_sampler.binding = 6;
        comparison_sampler.sampler = m_shadow_sampler;

        orendergraph::SamplerBinding depth_sampler{};
        depth_sampler.binding = 7;
        depth_sampler.sampler = m_shadow_depth_sampler;

        orendergraph::ResourceWriteDesc data_write{};
        data_write.resource_set_idx = frame.shadow_data_set_index;
        data_write.write_info.buffers = {directional, spot,         point, directional_lookup,
                                         spot_lookup, point_lookup, views};
        data_write.write_info.samplers = {comparison_sampler, depth_sampler};
        desc.resource_writes_desc.push_back(data_write);

        // Set 5: fixed-size atlas array
        orendergraph::ResourceSetDesc atlas_set{};
        atlas_set.resource_set_layout_idx = 5;
        desc.resource_sets_desc.push_back(atlas_set);
        frame.atlas_set_index = index++;

        orendergraph::ResourceWriteDesc atlas_write{};
        atlas_write.resource_set_idx = frame.atlas_set_index;
        atlas_write.write_info.textures.reserve(m_max_atlas_descriptors);
        for (uint32_t i = 0; i < m_max_atlas_descriptors; ++i)
            atlas_write.write_info.textures.push_back(atlas_binding(i, fallback));
        desc.resource_writes_desc.push_back(atlas_write);
    }
}

void PbrOpaqueRenderFeature::describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
{
    rg.read(m_desc.irradiance_map, ogfx::ImageState::ShaderRead);
    rg.read(m_desc.environment_map, ogfx::ImageState::ShaderRead);
    rg.read(m_desc.brdf_lut, ogfx::ImageState::ShaderRead);
    rg.write(m_out_image, ogfx::ImageState::RenderTarget, {ogfx::ImageAspect::Color}, ogfx::ImageState::RenderTarget, true);
    rg.write(m_depth_image, ogfx::ImageState::DepthStencil, {ogfx::ImageAspect::Depth}, ogfx::ImageState::DepthStencil, true);

    ogfx::RenderPassAttachmentDesc color{};
    color.format = ogfx::Format::RGBA16_FLOAT;
    color.load_op = ogfx::LoadOp::Clear;
    color.store_op = ogfx::StoreOp::Store;
    color.initial_state = ogfx::ImageState::RenderTarget;
    color.final_state = ogfx::ImageState::RenderTarget;
    color.image_aspect = ogfx::ImageAspect::Color;

    ogfx::RenderPassAttachmentDesc depth{};
    depth.format = ogfx::Format::D32_FLOAT;
    depth.load_op = ogfx::LoadOp::Clear;
    depth.store_op = ogfx::StoreOp::Store;
    depth.initial_state = ogfx::ImageState::DepthStencil;
    depth.final_state = ogfx::ImageState::DepthStencil;
    depth.image_aspect = ogfx::ImageAspect::Depth;
    desc.render_pass_desc.attachments = {color, depth};

    ogfx::Swapchain& swapchain = m_desc.graphics.swapchain();
    ogfx::FramebufferDesc framebuffer{};
    framebuffer.attachments = {rg.get_resource(m_out_image_view), rg.get_resource(m_depth_image_view)};
    framebuffer.width = swapchain.width();
    framebuffer.height = swapchain.height();
    desc.framebuffers_desc = {framebuffer};

    const std::filesystem::path shader_dir = "shaders";
    ogfx::ShaderDesc vertex{};
    vertex.stage = ogfx::ShaderStage::Vertex;
    vertex.entry_point = "VSMain";
    vertex.bytecode = load_shader(shader_dir / ("pbr/pbr_opaque.vert." OGRAPHICS_SHADER_FORMAT));
    desc.vertex_shader_desc = vertex;

    ogfx::ShaderDesc fragment{};
    fragment.stage = ogfx::ShaderStage::Fragment;
    fragment.entry_point = "PSMain";
    fragment.bytecode = load_shader(shader_dir / ("pbr/pbr_opaque.frag." OGRAPHICS_SHADER_FORMAT));
    desc.fragment_shader_desc = fragment;

    desc.viewport.dynamic_viewport = false;
    desc.viewport.dynamic_scissor = false;
    ogfx::Viewport viewport{};
    viewport.width = static_cast<float>(swapchain.width());
    viewport.height = static_cast<float>(swapchain.height());
    viewport.max_depth = 1.0f;
    desc.viewport.viewports = {viewport};
    ogfx::Scissor scissor{};
    scissor.width = swapchain.width();
    scissor.height = swapchain.height();
    desc.viewport.scissors = {scissor};

    ogfx::InlineConstantRange vertex_constants{};
    vertex_constants.offset = 0;
    vertex_constants.size = sizeof(DrawConstants);
    vertex_constants.stages = ogfx::ShaderStageFlags::Vertex;
    desc.inline_constants_ranges.push_back(vertex_constants);

    ogfx::InlineConstantRange fragment_constants{};
    fragment_constants.offset = sizeof(DrawConstants);
    fragment_constants.size = sizeof(LightingConstants) + sizeof(MaterialConstants) + sizeof(CameraConstants);
    fragment_constants.stages = ogfx::ShaderStageFlags::Fragment;
    desc.inline_constants_ranges.push_back(fragment_constants);

    describe_resource_layouts(desc);
    describe_resource_sets(rg, desc);

    desc.vertex_input = standard_vertex_layout();
    desc.input_assembly.topology = ogfx::PrimitiveTopology::TriangleList;
    desc.input_assembly.primitive_restart_enable = false;
    desc.rasterization.polygon_mode = ogfx::PolygonMode::Fill;
    desc.rasterization.cull_mode = ogfx::CullMode::Back;
    desc.rasterization.front_face = ogfx::FrontFace::CounterClockwise;
    desc.multisampling.rasterization_samples = ogfx::SampleCount::Count1;
    desc.depth_stencil.depth_test_enable = true;
    desc.depth_stencil.depth_write_enable = true;
    desc.depth_stencil.depth_compare_op = ogfx::CompareOp::Less;
    desc.depth_stencil.stencil_test_enable = false;
    ogfx::ColorBlendAttachmentDesc blend{};
    blend.blend_enable = false;
    blend.write_mask = ogfx::ColorComponent::All;
    desc.color_blend.attachments = {blend};
    desc.width = swapchain.width();
    desc.height = swapchain.height();
    desc.clear_values = {{.type = ogfx::ClearValueType::Color, .color = {0.0f, 0.0f, 0.0f, 1.0f}},
                         {.type = ogfx::ClearValueType::DepthStencil, .depth = 1.0f, .stencil = 0}};
}

void PbrOpaqueRenderFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_pbr_node = rg.add_node<orendergraph::RasterContext>(
        "PBR Opaque", [this](orendergraph::RenderGraph& graph, orendergraph::RasterContext::Desc& desc)
        { 
            describe_pipeline(graph, desc); 
        }
    );

    auto& context = m_pbr_node->context();
    for (FrameResources& frame : m_frame_resources)
    {
        frame.material_resource_sets = std::make_unique<ResourceSetCache<PbrMaterialHandle, PbrMaterialHash>>(
            rg.device(), rg.get_resource_allocator(), *context.resource_set_layouts[1]
        );
    }

    m_pbr_node->set_pre_execute([this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
                                       orendergraph::RenderGraphNode<orendergraph::RasterContext>& node)
        { 
            pre_execute(graph, cmd, node); 
        }
    );

    m_pbr_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                                   orendergraph::RenderGraphNode<orendergraph::RasterContext>&)
        { 
            execute(cmd, m_frame_resources[m_desc.graphics.current_frame()]); 
        }
    );
}

void PbrOpaqueRenderFeature::pre_execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                         orendergraph::RenderGraphNode<orendergraph::RasterContext>& node)
{
    FrameResources& frame = m_frame_resources[m_desc.graphics.current_frame()];
    update_lights(rg, cmd, frame);
    update_shadows(rg, frame);
    update_materials(frame);
    orendergraph::NodePreExecute<orendergraph::RasterContext>::execute(rg, cmd, node);
}

void PbrOpaqueRenderFeature::update_lights(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                           FrameResources& frame)
{
    const uint32_t frame_index = m_desc.graphics.current_frame();
    auto& context = m_pbr_node->context();
    m_directional_light_events.capture(m_desc.events);
    m_point_light_events.capture(m_desc.events);
    m_spot_light_events.capture(m_desc.events);

    if (frame.directional_lights.process_frame(cmd, rg, m_directional_light_events.get_events(frame_index), m_desc.transforms))
    {
        auto& buffer = frame.directional_lights.get_buffer();
        frame.directional_light_write.write_info.buffers[0].buffer = buffer.get_handle();
        frame.directional_light_write.write_info.buffers[0].range = buffer.get_capacity();
        context.update_resource_set(rg, frame.directional_light_write);
    }

    if (frame.point_lights.process_frame(cmd, rg, m_point_light_events.get_events(frame_index), m_desc.transforms))
    {
        auto& buffer = frame.point_lights.get_buffer();
        frame.point_light_write.write_info.buffers[0].buffer = buffer.get_handle();
        frame.point_light_write.write_info.buffers[0].range = buffer.get_capacity();
        context.update_resource_set(rg, frame.point_light_write);
    }

    if (frame.spot_lights.process_frame(cmd, rg, m_spot_light_events.get_events(frame_index), m_desc.transforms))
    {
        auto& buffer = frame.spot_lights.get_buffer();
        frame.spot_light_write.write_info.buffers[0].buffer = buffer.get_handle();
        frame.spot_light_write.write_info.buffers[0].range = buffer.get_capacity();
        context.update_resource_set(rg, frame.spot_light_write);
    }

    m_directional_light_events.clear(frame_index);
    m_point_light_events.clear(frame_index);
    m_spot_light_events.clear(frame_index);
}

void PbrOpaqueRenderFeature::update_atlas_descriptors(orendergraph::RenderGraph& rg, FrameResources& frame)
{
    const auto fallback = m_desc.shadows.fallback_view(ShadowMapType::Directional);
    const auto pages = m_desc.shadows.atlas_pages();
    const uint32_t maximum = m_max_atlas_descriptors;

    std::vector<FrameResources::PageBinding> desired(maximum);
    for (const auto& page : pages)
    {
        if (page.handle.index >= maximum)
            throw std::runtime_error("Shadow atlas page index is outside PBR descriptor array");

        if (!page.sampled_view.is_valid())
            throw std::runtime_error("Shadow atlas page has an invalid sampled view");

        desired[page.handle.index] = {page.handle.generation, page.sampled_view};
    }

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = frame.atlas_set_index;
    for (uint32_t i = 0; i < maximum; ++i)
    {
        const auto& wanted = desired[i];
        const auto& current = frame.atlas_bindings[i];
        if (wanted.generation == current.generation && wanted.view == current.view)
            continue;

        write.write_info.textures.push_back(atlas_binding(i, wanted.view.is_valid() ? wanted.view : fallback));
    }

    if (!write.write_info.textures.empty())
        m_pbr_node->context().update_resource_set(rg, write);

    frame.atlas_bindings = std::move(desired);
}


void PbrOpaqueRenderFeature::update_shadow_light(FrameResources& frame, ShadowMapType type, Entity light,
                                                 ShadowDirtyRecords& dirty)
{
    const uint32_t type_index = shadow_type_index(type);

    auto& slots = frame.shadow_header_slots[type_index];
    auto& headers = frame.shadow_header_data[type_index];
    auto& lookups = frame.shadow_lookup_data[type_index];

    const auto& settings = m_desc.shadows.projection_settings();

    GpuAtlasShadowHeader header{};
    Vector4 projection_parameters(0.0f);

    uint32_t light_index = 0;
    uint32_t count = 0;
    bool has_light = false;

    switch (type)
    {
    case ShadowMapType::Directional:
    {
        const auto* directional = m_desc.components.get<DirectionalLight>(light);
        const auto* shadow = m_desc.components.get<DirectionalShadow>(light);

        if (directional)
        {
            has_light = true;
            light_index = m_desc.components.get_storage<DirectionalLight>().get_index(light);

            if (shadow)
            {
                count = m_desc.shadows.view_count(type, light);
                header = make_shadow_header(*shadow, 0, count);
            }
        }
        break;
    }

    case ShadowMapType::Spot:
    {
        const auto* spot = m_desc.components.get<SpotLight>(light);
        const auto* shadow = m_desc.components.get<SpotShadow>(light);

        if (spot)
        {
            has_light = true;
            light_index = m_desc.components.get_storage<SpotLight>().get_index(light);

            if (shadow)
            {
                count = m_desc.shadows.view_count(type, light);
                header = make_shadow_header(*shadow, 0, count);

                const float near_plane = std::max(settings.spot_near_plane, 0.001f);
                const float far_plane = std::max(spot->range, near_plane + 0.01f);
                const float projection_scale = 0.5f / std::tan(spot->outer_angle * 0.5f);

                projection_parameters = Vector4(near_plane, far_plane, projection_scale, 0.0f);
            }
        }
        break;
    }

    case ShadowMapType::Point:
    {
        const auto* point = m_desc.components.get<PointLight>(light);
        const auto* shadow = m_desc.components.get<PointShadow>(light);

        if (point)
        {
            has_light = true;
            light_index = m_desc.components.get_storage<PointLight>().get_index(light);

            if (shadow)
            {
                count = m_desc.shadows.view_count(type, light);
                header = make_shadow_header(*shadow, 0, count);

                const float near_plane = std::max(settings.point_near_plane, 0.001f);
                const float far_plane = std::max(point->range, near_plane + 0.01f);

                projection_parameters = Vector4(near_plane, far_plane, 0.0f, 0.0f);
            }
        }
        break;
    }

    default:
        throw std::logic_error("Invalid shadow map type");
    }

    if (count == 0)
    {
        frame.shadow_view_ranges.release(type, light);
        if (const auto index = slots.find(light))
        {
            headers[*index] = {};
            dirty.headers[type_index].push_back(*index);

            slots.release(light);
        }
    }
    else
    {
        std::vector<GpuAtlasShadowView> views;
        views.reserve(count);

        for (uint32_t j = 0; j < count; ++j)
        {
            const auto view = m_desc.shadows.shadow_view(type, light, j);
            if (!view)
                throw std::logic_error("Missing shadow atlas view");

            const auto page = m_desc.shadows.atlas_page(view->placement.handle.page);
            if (!page || page->handle.index >= m_max_atlas_descriptors)
                throw std::logic_error("Invalid shadow atlas page");

            const auto& tile = view->placement.tile;
            const float inverse_atlas = 1.0f / static_cast<float>(page->resolution);

            GpuAtlasShadowView gpu{};
            gpu.view_projection = view->view_projection;
            gpu.atlas_uv = Vector4(tile.x * inverse_atlas, tile.y * inverse_atlas, tile.size * inverse_atlas, tile.size * inverse_atlas);
            gpu.distances.w = static_cast<float>(view->resolution);
            gpu.projection_parameters = projection_parameters;
            gpu.indices = {page->handle.index, static_cast<uint32_t>(type), j, 0u};

            if (type == ShadowMapType::Directional)
            {
                const auto* cascade = m_desc.shadows.cascade_info(light, j);
                if (!cascade)
                    throw std::logic_error("Missing cascade metadata");

                gpu.distances = Vector4(cascade->cascade.near_distance, cascade->cascade.far_distance,
                                        cascade->cascade.render_far_distance, static_cast<float>(view->resolution));

                gpu.projection_parameters = Vector4(cascade->projection.near_plane, cascade->projection.far_plane,
                                                    1.0f / (2.0f * cascade->projection.half_extent), 0.0f);
            }

            views.push_back(gpu);
        }

        // Allocate or reuse view range
        const auto range = frame.shadow_view_ranges.acquire(type, light, count);
        if (!range)
            throw std::runtime_error("Shadow view metadata capacity exhausted");

        const uint32_t header_index = slots.acquire(light);
        if (headers.size() <= header_index)
            headers.resize(size_t(header_index) + 1);

        header.view_range = {range->first, range->count, 0u, 0u};
        headers[header_index] = header;
        dirty.headers[type_index].push_back(header_index);

        auto& records = frame.shadow_view_data;
        const size_t required = size_t(range->first) + range->count;
        if (records.size() < required)
            records.resize(required);

        for (uint32_t j = 0; j < count; ++j)
        {
            const uint32_t record_index = range->first + j;
            records[record_index] = views[j];
            dirty.views.push_back(record_index);
        }
    }

    // Lookups follow the light component's ECS storage index
    if (has_light)
    {
        if (lookups.size() <= light_index)
            lookups.resize(size_t(light_index) + 1);

        GpuAtlasShadowLookup lookup{};
        if (const auto header_index = slots.find(light))
            lookup.data_index = *header_index;

        lookups[light_index] = lookup;
        dirty.lookups[type_index].push_back(light_index);
    }
}

void PbrOpaqueRenderFeature::reconcile_light_lookups(FrameResources& frame, ShadowDirtyRecords& dirty, bool force_all)
{
    auto reconcile = [&]<typename TLight>(ShadowMapType type)
    {
        const uint32_t type_index = shadow_type_index(type);
        if (!force_all && !frame.light_order_dirty[type_index])
            return;

        auto& storage = m_desc.components.get_storage<TLight>();
        auto& previous = frame.light_order[type_index];
        auto& lookups = frame.shadow_lookup_data[type_index];
        auto& slots = frame.shadow_header_slots[type_index];

        std::vector<Entity> current;
        current.reserve(storage.size());
        for (uint32_t i = 0; i < storage.size(); ++i)
            current.push_back(storage.entity_at(i));

        const size_t count = std::max({previous.size(), current.size(), size_t{1}});
        if (lookups.size() < count)
            lookups.resize(count);

        for (size_t i = 0; i < count; ++i)
        {
            const bool old_exists = i < previous.size();
            const bool new_exists = i < current.size();
            const bool changed = force_all || old_exists != new_exists || (old_exists && new_exists && previous[i] != current[i]);
            if (!changed)
                continue;

            GpuAtlasShadowLookup lookup{};
            if (new_exists)
            {
                if (const auto header = slots.find(current[i]))
                    lookup.data_index = *header;
            }

            lookups[i] = lookup;
            dirty.lookups[type_index].push_back(static_cast<uint32_t>(i));
        }

        previous = std::move(current);
        frame.light_order_dirty[type_index] = false;
    };

    reconcile.template operator()<DirectionalLight>(ShadowMapType::Directional);
    reconcile.template operator()<SpotLight>(ShadowMapType::Spot);
    reconcile.template operator()<PointLight>(ShadowMapType::Point);
}

void PbrOpaqueRenderFeature::upload_shadow_changes(orendergraph::RenderGraph& rg, FrameResources& frame,
                                                   ShadowDirtyRecords& dirty)
{
    auto& context = m_pbr_node->context();

    upload_modified_records(rg, context, frame.directional_shadows, frame.directional_shadow_write, frame.shadow_header_data[0], 
                            dirty.headers[0]);

    upload_modified_records(rg, context, frame.spot_shadows, frame.spot_shadow_write, frame.shadow_header_data[1],
                            dirty.headers[1]);

    upload_modified_records(rg, context, frame.point_shadows, frame.point_shadow_write, frame.shadow_header_data[2],
                            dirty.headers[2]);

    upload_modified_records(rg, context, frame.shadow_views, frame.shadow_views_write, frame.shadow_view_data,
                            dirty.views);

    upload_modified_records(rg, context, frame.directional_shadow_lookup, frame.directional_lookup_write, frame.shadow_lookup_data[0], 
                            dirty.lookups[0]);

    upload_modified_records(rg, context, frame.spot_shadow_lookup, frame.spot_lookup_write, frame.shadow_lookup_data[1],
                            dirty.lookups[1]);

    upload_modified_records(rg, context, frame.point_shadow_lookup, frame.point_lookup_write, frame.shadow_lookup_data[2], 
                            dirty.lookups[2]);
}

void PbrOpaqueRenderFeature::update_shadows(orendergraph::RenderGraph& rg, FrameResources& frame)
{
    const auto batch = m_desc.shadows.changes_since(frame.last_shadow_change_sequence);
    const bool full_snapshot = !frame.shadows_initialized || batch.requires_snapshot;
    const bool light_order_changed = std::any_of(frame.light_order_dirty.begin(), frame.light_order_dirty.end(),
                                                 [](bool changed) { return changed; });

    if (!full_snapshot && batch.changes.empty() && !light_order_changed)
    {
        return;
    }

    ShadowDirtyRecords dirty{};
    bool atlas_pages_changed = full_snapshot;
    if (full_snapshot)
    {
        frame.shadow_view_ranges = ShadowViewRangeTable{};
        frame.shadow_header_slots = {};
        frame.shadow_header_data = {};
        frame.shadow_lookup_data = {};
        frame.light_order = {};
        frame.shadow_view_data.clear();

        for (Entity light : m_desc.components.entities_with<DirectionalShadow>())
        {
            update_shadow_light(frame, ShadowMapType::Directional, light, dirty);
        }

        for (Entity light : m_desc.components.entities_with<SpotShadow>())
        {
            update_shadow_light(frame, ShadowMapType::Spot, light, dirty);
        }

        for (Entity light : m_desc.components.entities_with<PointShadow>())
        {
            update_shadow_light(frame, ShadowMapType::Point, light, dirty);
        }
    }
    else
    {
        std::unordered_set<ShadowViewOwner, ShadowViewOwnerHash> changed_lights;
        for (const ShadowChange& change : batch.changes)
        {
            switch (change.kind)
            {
            case ShadowChangeKind::LightUpdated:
            case ShadowChangeKind::LightRemoved:
                changed_lights.insert({change.light_type, change.light});
                break;

            case ShadowChangeKind::PageCreated:
            case ShadowChangeKind::PageRemoved:
                atlas_pages_changed = true;
                break;
            }
        }

        for (const ShadowViewOwner& owner : changed_lights)
        {
            update_shadow_light(frame, owner.type, owner.light, dirty);
        }
    }

    // Atlas descriptors change only when pages change
    if (atlas_pages_changed)
        update_atlas_descriptors(rg, frame);

    // Repairs ECS light indices
    reconcile_light_lookups(frame, dirty, full_snapshot);

    // Upload affected ranges, restoring complete buffers only
    // when their underlying allocation has grown/replaced
    upload_shadow_changes(rg, frame, dirty);

    // Advance only after every upload succeeds
    frame.last_shadow_change_sequence = batch.latest_sequence;
    frame.shadows_initialized = true;

    // Every frame-in-flight slot must consume an entry before the producer may discard it
    const bool all_initialized = std::all_of(m_frame_resources.begin(), m_frame_resources.end(),
                                             [](const FrameResources& value) { return value.shadows_initialized; });

    if (all_initialized)
    {
        uint64_t minimum = batch.latest_sequence;
        for (const FrameResources& value : m_frame_resources)
        {
            minimum = std::min(minimum, value.last_shadow_change_sequence);
        }

        m_desc.shadows.prune_changes_through(minimum);
    }
}

void PbrOpaqueRenderFeature::update_materials(FrameResources& frame)
{
    const uint32_t frame_index = m_desc.graphics.current_frame();
    m_renderable_events.capture(m_desc.events);
    const auto& events = m_renderable_events.get_events(frame_index);
    auto& cache = *frame.material_resource_sets;
    auto& materials = m_desc.graphics.materials();

    const auto release_renderable = [&](Entity entity)
    {
        const auto it = frame.renderable_materials.find(entity);
        if (it == frame.renderable_materials.end())
            return;

        const PbrMaterialHandle old = it->second;
        frame.renderable_materials.erase(it);

        cache.release(old);
        if (cache.reference_count(old) == 0)
            frame.pending_materials.erase(old);
    };

    const auto acquire_renderable = [&](Entity entity, bool modified)
    {
        const PbrOpaqueRenderable* renderable = m_desc.components.get<PbrOpaqueRenderable>(entity);
        if (!renderable || !materials.get(renderable->material))
        {
            release_renderable(entity);
            return;
        }

        const PbrMaterialHandle material = renderable->material;
        auto it = frame.renderable_materials.find(entity);
        if (it != frame.renderable_materials.end())
        {
            if (it->second == material)
            {
                if (modified)
                    frame.pending_materials.insert(material);
                return;
            }

            release_renderable(entity);
        }

        const bool first_reference = cache.reference_count(material) == 0;
        if (!cache.acquire(material))
            return;

        frame.renderable_materials[entity] = material;

        if (first_reference)
            frame.pending_materials.insert(material);
    };

    if (!frame.materials_initialized)
    {
        for (Entity entity : m_desc.components.entities_with<PbrOpaqueRenderable>())
            acquire_renderable(entity, false);

        frame.materials_initialized = true;
    }

    for (const auto& event : events)
    {
        if (event.type == ComponentEventType::Removed)
            release_renderable(event.entity);
        else
            acquire_renderable(event.entity, event.type == ComponentEventType::Modified);
    }
    m_renderable_events.clear(frame_index);

    // Acquire the default material exactly once per frame resource set
    if (!frame.default_material_acquired && cache.acquire(m_default_material))
    {
        frame.default_material_acquired = true;
        frame.pending_materials.insert(m_default_material);
    }

    auto& textures = m_desc.graphics.gpu_textures();
    const std::vector<PbrMaterialHandle> pending(frame.pending_materials.begin(), frame.pending_materials.end());

    for (PbrMaterialHandle handle : pending)
    {
        const PbrOpaqueMaterial* material = materials.get(handle);
        if (!material)
        {
            frame.pending_materials.erase(handle);
            continue;
        }

        const auto material_textures = get_material_textures(*material);
        ogfx::ResourceSetWriteInfo writes{};
        bool all_ready = true;

        for (uint32_t binding = 0; binding < material_texture_count; ++binding)
        {
            TextureHandle texture = material_textures[binding];
            if (!texture.is_valid())
                texture = m_desc.graphics.missing_texture();

            if (!textures.is_resident(texture) && !textures.is_pending(texture) && !textures.is_uploading(texture))
                textures.make_resident(texture);

            const ogfx::ImageView* image_view = nullptr;
            if (texture == m_desc.graphics.missing_texture())
            {
                image_view = textures.get_view(m_desc.graphics.missing_texture_view());
            }
            else
            {
                auto it = m_texture_views.find(texture);
                if (it == m_texture_views.end() || !textures.is_view_valid(it->second))
                {
                    const ogfx::Image* image = textures.get_image(texture);
                    if (image)
                    {
                        TextureViewDesc desc{};
                        desc.mip_level_count = image->mip_levels();
                        const TextureViewHandle view = textures.create_view(texture, desc);
                        if (view.is_valid())
                            m_texture_views[texture] = view;
                    }
                }
                it = m_texture_views.find(texture);
                if (it != m_texture_views.end())
                    image_view = textures.get_view(it->second);
            }

            if (!image_view)
            {
                all_ready = false;
                continue;
            }

            ogfx::ImageBinding write{};
            write.binding = binding;
            write.image_state = ogfx::ImageState::ShaderRead;
            write.image_view = image_view;
            writes.textures.push_back(write);
        }

        if (!writes.textures.empty())
            cache.update(handle, writes);

        if (all_ready)
            frame.pending_materials.erase(handle);
    }
}

void PbrOpaqueRenderFeature::bind_frame_sets(ogfx::CommandBuffer& cmd, const FrameResources& frame)
{
    auto& ctx = m_pbr_node->context();
    const uint32_t frame_index = m_desc.graphics.current_frame();
    const uint32_t frame_count = m_desc.graphics.max_frames_in_flight();

    bind_set(cmd, ctx, 0, frame_index);
    bind_set(cmd, ctx, 2, frame_count);
    bind_set(cmd, ctx, 3, frame_count + 1);
    bind_set(cmd, ctx, 4, frame.shadow_data_set_index);
    bind_set(cmd, ctx, 5, frame.atlas_set_index);
}

void PbrOpaqueRenderFeature::push_frame_constants(ogfx::CommandBuffer& cmd)
{
    auto& ctx = m_pbr_node->context();
    LightingConstants lights{};
    lights.directional_light_count = static_cast<uint32_t>(m_desc.components.get_storage<DirectionalLight>().size());
    lights.point_light_count = static_cast<uint32_t>(m_desc.components.get_storage<PointLight>().size());
    lights.spot_light_count = static_cast<uint32_t>(m_desc.components.get_storage<SpotLight>().size());

    ogfx::InlineConstantsInfo push{};
    push.layout = ctx.pipeline_layout;
    push.stages = ogfx::ShaderStageFlags::Fragment;
    push.offset = sizeof(DrawConstants);
    push.size = sizeof(lights);
    push.data = &lights;
    cmd.set_inline_constants(push);

    const Matrix4& camera_world = m_desc.transforms.get_world_matrix(m_desc.camera);
    CameraConstants camera{};
    camera.position = Vector4(Vector3(camera_world[3]), 1.0f);
    camera.forward = Vector4(normalize(Vector3(camera_world * Vector4(0.0f, 0.0f, -1.0f, 0.0f))), 0.0f);
    push.offset = sizeof(DrawConstants) + sizeof(LightingConstants) + sizeof(MaterialConstants);
    push.size = sizeof(camera);
    push.data = &camera;
    cmd.set_inline_constants(push);
}

void PbrOpaqueRenderFeature::draw_renderables(ogfx::CommandBuffer& cmd, FrameResources& frame)
{
    auto& ctx = m_pbr_node->context();
    const CameraData camera = m_desc.cameras.get_camera_data(m_desc.camera, m_desc.camera_type);
    auto& meshes = m_desc.graphics.gpu_meshes();
    auto& materials = m_desc.graphics.materials();

    for (Entity entity : m_desc.components.entities_with<PbrOpaqueRenderable>())
    {
        const PbrOpaqueRenderable* renderable = m_desc.components.get<PbrOpaqueRenderable>(entity);
        if (!renderable)
            continue;

        if (!meshes.is_resident(renderable->mesh))
        {
            meshes.make_resident(renderable->mesh);
            continue;
        }

        const GpuMeshDrawData draw = meshes.get_draw_data(renderable->mesh);
        if (!draw.is_valid())
            continue;

        const PbrOpaqueMaterial* original = materials.get(renderable->material);
        if (!original)
            continue;

        PbrMaterialHandle material_handle = renderable->material;
        if (frame.pending_materials.contains(material_handle) || !frame.material_resource_sets->get(material_handle))
            material_handle = m_default_material;

        const PbrOpaqueMaterial* material = materials.get(material_handle);
        const ogfx::ResourceSet* material_set = frame.material_resource_sets->get(material_handle);
        if (!material || !material_set || frame.pending_materials.contains(material_handle))
            continue;

        for (const GpuMeshVertexBinding& vertex : draw.vertex_bindings)
        {
            ogfx::VertexBufferBindInfo bind{};
            bind.buffer = vertex.buffer;
            bind.binding = vertex.binding;
            bind.offset = vertex.offset;
            cmd.bind_vertex_buffer(bind);
        }

        if (draw.is_indexed())
        {
            ogfx::IndexBufferBindInfo bind{};
            bind.buffer = draw.index_buffer;
            bind.offset = draw.index_offset;
            bind.index_type = draw.index_type;
            cmd.bind_index_buffer(bind);
        }

        DrawConstants draw_constants{};
        draw_constants.model = m_desc.transforms.get_world_matrix(entity);
        draw_constants.view_projection = camera.view_projection;
        ogfx::InlineConstantsInfo push{};
        push.layout = ctx.pipeline_layout;
        push.stages = ogfx::ShaderStageFlags::Vertex;
        push.offset = 0;
        push.size = sizeof(draw_constants);
        push.data = &draw_constants;
        cmd.set_inline_constants(push);

        ogfx::ResourceSetBindInfo bind_material{};
        bind_material.layout = ctx.pipeline_layout;
        bind_material.pipeline_type = ogfx::PipelineType::Graphics;
        bind_material.set_index = 1;
        bind_material.resource_set = const_cast<ogfx::ResourceSet*>(material_set);
        cmd.bind_resource_set(bind_material);

        MaterialConstants material_constants{};
        material_constants.base_color = material->base_color_factor;
        material_constants.factors = Vector4(material->metallic_factor, material->roughness_factor,
                                             material->normal_scale, material->occlusion_strength);
        material_constants.emissive =Vector4(material->emissive_factor.x, material->emissive_factor.y, 
                                             material->emissive_factor.z, 0.0f);

        if (material->base_color_texture.is_valid())
            material_constants.texture_flags |= has_base_color;
        if (material->metallic_roughness_texture.is_valid())
            material_constants.texture_flags |= has_metallic_roughness;
        if (material->normal_texture.is_valid())
            material_constants.texture_flags |= has_normal;
        if (material->occlusion_texture.is_valid())
            material_constants.texture_flags |= has_occlusion;
        if (material->emissive_texture.is_valid())
            material_constants.texture_flags |= has_emissive;

        push.stages = ogfx::ShaderStageFlags::Fragment;
        push.offset = sizeof(DrawConstants) + sizeof(LightingConstants);
        push.size = sizeof(material_constants);
        push.data = &material_constants;
        cmd.set_inline_constants(push);

        if (draw.is_indexed())
        {
            ogfx::DrawIndexedInfo info{};
            info.index_count = draw.index_count;
            info.first_index = 0;
            cmd.draw_indexed(info);
        }
        else
        {
            ogfx::DrawInfo info{};
            info.vertex_count = draw.vertex_count;
            info.first_vertex = 0;
            cmd.draw(info);
        }
    }
}

void PbrOpaqueRenderFeature::execute(ogfx::CommandBuffer& cmd, FrameResources& frame)
{
    push_frame_constants(cmd);
    bind_frame_sets(cmd, frame);
    draw_renderables(cmd, frame);
}

} // namespace omega