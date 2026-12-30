#include <omega_pbr_surface/features/geometry/pbr_opaque_feature.hpp>

#include <omega_shadows/resources/shadow_data_provider.hpp>
#include <omega_lights/resources/light_data_provider.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/node_context/raster_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/resource_allocator.hpp>

#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/matrix_transform.hpp>
#include <omega/core/math/vector3.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega_lights/resources/gpu_light_data.hpp>
#include <omega_graphics/loader/loader.hpp>
#include <omega_graphics/mesh/vertex.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/assets/assets/material/material_bindings.hpp>
#include <omega_opaque_material/material/materials/opaque_material_gpu_traits.hpp>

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
    float normal_variance_scale = 1.f;
    float mip_variance_scale = 1.f;
};

static_assert(sizeof(MaterialConstants) == 64);

constexpr uint32_t has_base_color = 1u << 0;
constexpr uint32_t has_metallic_roughness = 1u << 1;
constexpr uint32_t has_normal = 1u << 2;
constexpr uint32_t has_occlusion = 1u << 3;
constexpr uint32_t has_emissive = 1u << 4;
constexpr uint32_t alpha_mask_enabled = 1u << 5;
constexpr uint32_t double_sided_enabled = 1u << 6;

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

PbrOpaqueRenderFeature::PbrOpaqueRenderFeature(const PbrOpaqueRenderFeatureDesc& desc) : m_desc(desc)
{
    set_settings(desc.settings);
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

void PbrOpaqueRenderFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    m_extent = resolve_extent();

    if (!m_desc.frame_index)
        throw std::runtime_error("PBR frame index provider not specified");

    if (!m_desc.view || !m_desc.view_pose)
        throw std::runtime_error("PBR render view provider not specified");

    if (!m_desc.render_items)
        throw std::runtime_error("PBR render item provider not specified");

    validate_shadow_limits(rg);

    create_resources(rg);
    m_material_sampler = rg.create_resource<ogfx::Sampler>(ogfx::SamplerDesc{});
    m_material_sampler_ptr = rg.get_resource(m_material_sampler);
    m_bindings = std::make_unique<MaterialBindingCache>(rg.device(), m_desc.graphics.resource_allocator());
    add_node(rg);
}

void PbrOpaqueRenderFeature::set_view_provider(std::function<RenderView()> view, std::function<RenderViewPose()> pose)
{
    if (!view || !pose)
        throw std::invalid_argument("Invalid PBR render view providers");

    m_desc.view = std::move(view);
    m_desc.view_pose = std::move(pose);
}

RenderExtent PbrOpaqueRenderFeature::resolve_extent() const
{
    if (!m_desc.extent)
        throw std::runtime_error("PBR render extent provider not specified");

    const RenderExtent extent = m_desc.extent();
    if (!extent.is_valid())
        throw std::runtime_error("Invalid PBR render extent");

    return extent;
}

void PbrOpaqueRenderFeature::create_output_resources(orendergraph::RenderGraph& rg)
{
    {
        ogfx::ImageDesc desc{};
        desc.width = m_extent.width;
        desc.height = m_extent.height;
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
        desc.width = m_extent.width;
        desc.height = m_extent.height;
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
}

void PbrOpaqueRenderFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    const RenderExtent extent = resolve_extent();
    if (extent == m_extent)
        return;

    m_extent = extent;

    orendergraph::RenderGraph& rg = ctx.render_graph();
    create_output_resources(rg);

    auto& raster = m_pbr_node->context();
    auto& desc = m_pbr_node->descriptor();

    ogfx::FramebufferDesc framebuffer{};
    framebuffer.attachments = {rg.get_resource(m_out_image_view), rg.get_resource(m_depth_image_view)};
    framebuffer.width = m_extent.width;
    framebuffer.height = m_extent.height;
    desc.framebuffers_desc = {framebuffer};
    raster.create_framebuffers(rg, desc);

    ogfx::Viewport viewport{};
    viewport.width = static_cast<float>(m_extent.width);
    viewport.height = static_cast<float>(m_extent.height);
    viewport.max_depth = 1.0f;
    desc.viewport.viewports = {viewport};

    ogfx::Scissor scissor{};
    scissor.width = m_extent.width;
    scissor.height = m_extent.height;
    desc.viewport.scissors = {scissor};

    raster.create_pipeline(rg, desc);

    desc.width = m_extent.width;
    desc.height = m_extent.height;
}

void PbrOpaqueRenderFeature::describe_resource_layouts(orendergraph::RasterContext::Desc& desc)
{
    // set 0: light buffers
    desc.resource_set_layouts_desc.push_back(m_desc.lights.resource_set_layout_desc());

    // Set 1: common opaque material
    desc.resource_set_layouts_desc.push_back(material_layout<OpaqueMaterial>());

    // Set 2: PBR-specific material
    desc.resource_set_layouts_desc.push_back(material_layout<PbrOpaqueMaterial>());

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
    // Set 3: global environment resources
    {
        orendergraph::ResourceSetDesc set{};
        set.resource_set_layout_idx = 3;
        desc.resource_sets_desc.push_back(set);

        orendergraph::ResourceWriteDesc write{};
        write.resource_set_idx = 0;
        auto ibl_image = [](uint32_t binding, auto view)
        {
            orendergraph::ImageBinding result{};
            result.binding = binding;
            result.image_view = view;
            result.image_state = ogfx::ImageState::ShaderRead;
            return result;
        };

        write.write_info.textures = {ibl_image(0, m_desc.environment_map_view), ibl_image(2, m_desc.brdf_lut_view),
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

const char* PbrOpaqueRenderFeature::fragment_shader() const
{
    return "pbr/pbr_opaque.frag." OGRAPHICS_SHADER_FORMAT;
}

void PbrOpaqueRenderFeature::describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
{
    rg.read(m_desc.irradiance_map, ogfx::ImageState::ShaderRead);
    rg.read(m_desc.environment_map, ogfx::ImageState::ShaderRead);
    rg.read(m_desc.brdf_lut, ogfx::ImageState::ShaderRead);
    rg.write(m_out_image, ogfx::ImageState::RenderTarget, {ogfx::ImageAspect::Color}, ogfx::ImageState::RenderTarget,
             true);
    rg.write(m_depth_image, ogfx::ImageState::DepthStencil, {ogfx::ImageAspect::Depth}, ogfx::ImageState::DepthStencil,
             true);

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

    ogfx::FramebufferDesc framebuffer{};
    framebuffer.attachments = {rg.get_resource(m_out_image_view), rg.get_resource(m_depth_image_view)};
    framebuffer.width = m_extent.width;
    framebuffer.height = m_extent.height;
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
    fragment.bytecode = load_shader(shader_dir / fragment_shader());
    desc.fragment_shader_desc = fragment;

    desc.viewport.dynamic_viewport = false;
    desc.viewport.dynamic_scissor = false;
    ogfx::Viewport viewport{};
    viewport.width = static_cast<float>(m_extent.width);
    viewport.height = static_cast<float>(m_extent.height);
    viewport.max_depth = 1.0f;
    desc.viewport.viewports = {viewport};
    ogfx::Scissor scissor{};
    scissor.width = static_cast<float>(m_extent.width);
    scissor.height = static_cast<float>(m_extent.height);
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
    desc.rasterization.cull_mode = m_desc.settings.allow_double_sided ? ogfx::CullMode::None : ogfx::CullMode::Back;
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
    desc.width = m_extent.width;
    desc.height = m_extent.height;
    desc.clear_values = {
        {.type = ogfx::ClearValueType::Color,
         .color = {m_desc.clear_color.x, m_desc.clear_color.y, m_desc.clear_color.z, m_desc.clear_color.w}},
        {.type = ogfx::ClearValueType::DepthStencil, .depth = 1.0f, .stencil = 0}};
}

void PbrOpaqueRenderFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_pbr_node = rg.add_node<orendergraph::RasterContext>(
        pass_name(), [this](orendergraph::RenderGraph& graph, orendergraph::RasterContext::Desc& desc)
        { describe_pipeline(graph, desc); });

    m_pbr_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                                   orendergraph::RenderGraphNode<orendergraph::RasterContext>&) { execute(cmd); });
}

void PbrOpaqueRenderFeature::bind_frame_sets(ogfx::CommandBuffer& cmd)
{
    auto& ctx = m_pbr_node->context();

    const uint32_t frame_index = m_desc.frame_index();

    bind_set(cmd, ctx, 0, m_desc.lights.resource_set(frame_index));
    bind_set(cmd, ctx, 3, ctx.resource_sets[0]);
    bind_set(cmd, ctx, 4, m_desc.shadows.shadow_data_set(frame_index));
    bind_set(cmd, ctx, 5, m_desc.shadows.atlas_set(frame_index));
}

void PbrOpaqueRenderFeature::push_frame_constants(ogfx::CommandBuffer& cmd, const PbrOpaqueRenderFeature& source)
{
    auto& ctx = m_pbr_node->context();

    const uint32_t frame_index = m_desc.frame_index();
    const GpuLightCounts lights = m_desc.lights.light_counts(frame_index);

    ogfx::InlineConstantsInfo push{};
    push.layout = ctx.pipeline_layout;
    push.stages = ogfx::ShaderStageFlags::Fragment;
    push.offset = sizeof(DrawConstants);
    push.size = sizeof(lights);
    push.data = &lights;
    cmd.set_inline_constants(push);

    CameraConstants camera{};
    camera.position = Vector4(source.m_desc.view_pose().position, 1.0f);
    camera.forward = Vector4(source.m_desc.view_pose().forward, 0.0f);
    push.offset = sizeof(DrawConstants) + sizeof(GpuLightCounts) + sizeof(MaterialConstants);
    push.size = sizeof(camera);
    push.data = &camera;
    cmd.set_inline_constants(push);
}

void PbrOpaqueRenderFeature::draw_renderables(ogfx::CommandBuffer& cmd, const PbrOpaqueRenderFeature& source)
{
    auto& ctx = m_pbr_node->context();

    for (const auto& item : source.m_prepared)
    {
        const auto& draw = item.mesh;
        const auto* material = &item.material;
        const auto* opaque = &item.opaque;
        const auto* opaque_set = item.opaque_set;
        const auto* pbr_set = item.pbr_set;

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
        draw_constants.model = item.model;
        draw_constants.view_projection = source.m_desc.view().view_projection;
        ogfx::InlineConstantsInfo push{};
        push.layout = ctx.pipeline_layout;
        push.stages = ogfx::ShaderStageFlags::Vertex;
        push.offset = 0;
        push.size = sizeof(draw_constants);
        push.data = &draw_constants;
        cmd.set_inline_constants(push);

        bind_set(cmd, ctx, 1, const_cast<ogfx::ResourceSet*>(opaque_set));
        bind_set(cmd, ctx, 2, const_cast<ogfx::ResourceSet*>(pbr_set));

        MaterialConstants material_constants{};
        const auto& aa = source.m_desc.settings;
        material_constants.normal_variance_scale = aa.specular_aa ? aa.normal_variance_scale : 0.f;
        material_constants.mip_variance_scale = aa.specular_aa ? aa.mip_variance_scale : 0.f;
        material_constants.base_color = opaque->base_color_factor;
        material_constants.alpha_cutoff = std::clamp(opaque->alpha_cutoff, 0.0f, 1.0f);
        material_constants.factors = Vector4(material->metallic_factor, material->roughness_factor,
                                             material->normal_scale, material->occlusion_strength);
        material_constants.emissive =
            Vector4(material->emissive_factor.x, material->emissive_factor.y, material->emissive_factor.z, 0.0f);

        if (opaque->base_color_texture.is_valid())
            material_constants.flags |= has_base_color;
        if (material->double_sided)
            material_constants.flags |= double_sided_enabled;
        if (opaque->alpha_mask)
            material_constants.flags |= alpha_mask_enabled;
        if (material->metallic_roughness_texture.is_valid())
            material_constants.flags |= has_metallic_roughness;
        if (material->normal_texture.is_valid())
            material_constants.flags |= has_normal;
        if (material->occlusion_texture.is_valid())
            material_constants.flags |= has_occlusion;
        if (material->emissive_texture.is_valid())
            material_constants.flags |= has_emissive;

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

void PbrOpaqueRenderFeature::prepare(AssetUsageContext& usage, AssetRequest request)
{
    m_prepared.clear();
    m_render_items.clear();
    m_desc.render_items(m_render_items);
    m_bindings->collect();
    auto& assets = m_desc.graphics.assets();
    auto& context = m_pbr_node->context();
    for (const auto& item : m_render_items)
    {
        const auto* metadata = assets.metadata(item.mesh);
        if (!metadata || !same_layout(metadata->vertex_input, standard_vertex_layout()))
            continue;

        auto mesh = assets.acquire(item.mesh, usage, request);
        auto material = assets.acquire(item.material, usage, request);
        if (!mesh || !mesh.view->is_valid() || !material.usable() || material.dependencies.empty())
            continue;

        const auto& opaque = material.dependencies.front();
        const auto* pbr_parameters = material.get<PbrOpaqueMaterial>();
        const auto* opaque_parameters = opaque.get<OpaqueMaterial>();
        if (!pbr_parameters || !opaque_parameters || !opaque.usable())
            continue;

        const auto* opaque_set = bind_material<OpaqueMaterial>(*m_bindings, opaque, *context.resource_set_layouts.at(1),
                                                               usage, m_material_sampler_ptr);
        const auto* pbr_set = bind_material<PbrOpaqueMaterial>(*m_bindings, material,
                                                               *context.resource_set_layouts.at(2), usage, nullptr);
        if (opaque_set && pbr_set)
            m_prepared.push_back({*mesh.view, item.model, *opaque_parameters, *pbr_parameters, opaque_set, pbr_set});
    }
}

void PbrOpaqueRenderFeature::execute(ogfx::CommandBuffer& cmd)
{
    push_frame_constants(cmd, *this);
    bind_frame_sets(cmd);
    draw_renderables(cmd, *this);
}

} // namespace omega
