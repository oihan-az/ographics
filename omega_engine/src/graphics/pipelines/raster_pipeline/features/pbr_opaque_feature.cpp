#include <omega/graphics/pipelines/raster_pipeline/features/pbr_opaque_feature.hpp>

#include <omega/graphics/pipelines/raster_pipeline/features/shadow_data_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/light_data_feature.hpp>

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

struct DrawConstants
{
    Matrix4 model;
    Matrix4 view_projection;
};

struct MaterialConstants
{
    Vector4 factors;
    Vector4 base_color;
    Vector4 emissive;
    uint32_t flags = 0;
    float alpha_cutoff = 0.5f;
    uint32_t padding1 = 0;
    uint32_t padding2 = 0;
};

static_assert(sizeof(MaterialConstants) == 64);

constexpr uint32_t has_base_color = 1u << 0;
constexpr uint32_t has_metallic_roughness = 1u << 1;
constexpr uint32_t has_normal = 1u << 2;
constexpr uint32_t has_occlusion = 1u << 3;
constexpr uint32_t has_emissive = 1u << 4;
constexpr uint32_t alpha_mask_enabled = 1u << 5;

struct CameraConstants
{
    Vector4 position;
    Vector4 forward;
};

void bind_set(ogfx::CommandBuffer& cmd, orendergraph::RasterContext& ctx, uint32_t set_index,
              ogfx::ResourceSet* resource_set)
{
    ogfx::ResourceSetBindInfo binding{};
    binding.layout = ctx.pipeline_layout;
    binding.pipeline_type = ogfx::PipelineType::Graphics;
    binding.set_index = set_index;
    binding.resource_set = resource_set;
    cmd.bind_resource_set(binding);
}

} // namespace

PbrOpaqueRenderFeature::PbrOpaqueRenderFeature(const PbrOpaqueRenderFeatureDesc& desc)
    : m_desc(desc), m_renderable_events(desc.graphics.max_frames_in_flight())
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
    const uint32_t requested = m_desc.shadows.max_atlas_descriptors();
    if (requested == 0 || total < fixed_sampled_images || requested > total - fixed_sampled_images)
    {
        throw std::runtime_error("PBR atlas page count exceeds sampled-image descriptor limits");
    }
}

void PbrOpaqueRenderFeature::create_frame_resources(orendergraph::RenderGraph& rg)
{
    m_frame_resources.resize(m_desc.graphics.max_frames_in_flight());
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
        desc.usage = ogfx::ImageUsage::DepthStencil | ogfx::ImageUsage::Sampled;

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
    desc.resource_set_layouts_desc.push_back(m_desc.lights.resource_set_layout_desc());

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

    // Set 4: shared shadow metadata
    desc.resource_set_layouts_desc.push_back(m_desc.shadows.shadow_data_layout_desc());

    // Set 5: shared shadow atlas pages
    desc.resource_set_layouts_desc.push_back(m_desc.shadows.atlas_layout_desc());
}

void PbrOpaqueRenderFeature::describe_resource_sets(orendergraph::RasterContext::Desc& desc)
{
    // Set 2: global material sampler
    {
        orendergraph::ResourceSetDesc set{};
        set.resource_set_layout_idx = 2;
        desc.resource_sets_desc.push_back(set);

        orendergraph::SamplerBinding binding{};
        binding.binding = 0;
        binding.sampler = m_sampler;

        orendergraph::ResourceWriteDesc write{};
        write.resource_set_idx = 0;
        write.write_info.samplers = {binding};
        desc.resource_writes_desc.push_back(write);
    }

    // Set 3: global environment resources
    {
        orendergraph::ResourceSetDesc set{};
        set.resource_set_layout_idx = 3;
        desc.resource_sets_desc.push_back(set);

        orendergraph::ResourceWriteDesc write{};
        write.resource_set_idx = 1;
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
    fragment_constants.size = sizeof(GpuLightCounts) + sizeof(MaterialConstants) + sizeof(CameraConstants);
    fragment_constants.stages = ogfx::ShaderStageFlags::Fragment;
    desc.inline_constants_ranges.push_back(fragment_constants);

    describe_resource_layouts(desc);
    describe_resource_sets(desc);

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
    uint32_t frame_index = m_desc.graphics.current_frame();
    FrameResources& frame = m_frame_resources[frame_index];

    update_materials(frame);
    orendergraph::NodePreExecute<orendergraph::RasterContext>::execute(rg, cmd, node);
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

    bind_set(cmd, ctx, 0, m_desc.lights.resource_set(frame_index));
    bind_set(cmd, ctx, 2, ctx.resource_sets[0]);
    bind_set(cmd, ctx, 3, ctx.resource_sets[1]);
    bind_set(cmd, ctx, 4, m_desc.shadows.shadow_data_set(frame_index));
    bind_set(cmd, ctx, 5, m_desc.shadows.atlas_set(frame_index));
}

void PbrOpaqueRenderFeature::push_frame_constants(ogfx::CommandBuffer& cmd)
{
    auto& ctx = m_pbr_node->context();

    const uint32_t frame_index = m_desc.graphics.current_frame();
    const GpuLightCounts lights = m_desc.lights.light_counts(frame_index);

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
    push.offset = sizeof(DrawConstants) + sizeof(GpuLightCounts) + sizeof(MaterialConstants);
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
        material_constants.alpha_cutoff = std::clamp(material->alpha_cutoff, 0.0f, 1.0f);

        if (material->base_color_texture.is_valid())
            material_constants.flags |= has_base_color;
        if (material->metallic_roughness_texture.is_valid())
            material_constants.flags |= has_metallic_roughness;
        if (material->normal_texture.is_valid())
            material_constants.flags |= has_normal;
        if (material->occlusion_texture.is_valid())
            material_constants.flags |= has_occlusion;
        if (material->emissive_texture.is_valid())
            material_constants.flags |= has_emissive;
        if (material->alpha_mask)
            material_constants.flags |= alpha_mask_enabled;

        push.stages = ogfx::ShaderStageFlags::Fragment;
        push.offset = sizeof(DrawConstants) + sizeof(GpuLightCounts);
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