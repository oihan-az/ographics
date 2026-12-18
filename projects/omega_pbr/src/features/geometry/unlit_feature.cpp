#include <omega_pbr/features/geometry/unlit_feature.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/render_view_utils.hpp>
#include <omega_graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega_graphics/loader/loader.hpp>
#include <omega_graphics/mesh/vertex.hpp>
#include <omega_graphics/renderable/renderable.hpp>
#include <omega_pbr/renderable/opaque_renderable.hpp>
#include <omega_pbr/material/materials/opaque_material_gpu_traits.hpp>
#include <omega_graphics/assets/assets/material/material_bindings.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_scene/transform/transform_system.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/shader.hpp>
#include <ogfx/resource_allocator.hpp>

#include <optional>

#include <algorithm>
#include <filesystem>
#include <stdexcept>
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
static_assert(sizeof(DrawConstants) == 128);

struct MaterialConstants
{
    Vector4 base_color;
    uint32_t alpha_mask = 0;
    float alpha_cutoff = 0.5f;
    uint32_t padding1 = 0;
    uint32_t padding2 = 0;
};
static_assert(sizeof(MaterialConstants) == 32);

// Like position_vertex_layout(), but also retains the primary UV stream
std::optional<ogfx::VertexInputStateDesc> textured_vertex_layout(const ogfx::VertexInputStateDesc& layout)
{
    auto result = position_vertex_layout(layout);
    if (!result)
        return std::nullopt;

    const auto uv =
        std::find_if(layout.attributes.begin(), layout.attributes.end(), [](const auto& a) { return a.location == 1; });
    if (uv == layout.attributes.end() || uv->format != ogfx::Format::RG32_FLOAT)
        return std::nullopt;

    const auto binding = std::find_if(layout.bindings.begin(), layout.bindings.end(),
                                      [&](const auto& b) { return b.binding == uv->binding; });
    if (binding == layout.bindings.end() || binding->input_rate != ogfx::VertexInputRate::Vertex)
        return std::nullopt;

    if (binding->binding != result->bindings.front().binding)
        result->bindings.push_back(*binding);
    result->attributes.push_back(*uv);
    return result;
}

const GpuMeshVertexBinding* find_vertex_binding(const GpuMeshDrawData& mesh, uint32_t binding)
{
    const auto it = std::find_if(mesh.vertex_bindings.begin(), mesh.vertex_bindings.end(),
                                 [binding](const auto& v) { return v.binding == binding; });
    return it != mesh.vertex_bindings.end() && it->buffer ? &*it : nullptr;
}
} // namespace

UnlitRenderFeature::UnlitRenderFeature(const ScenePipelineDesc& desc) : m_desc(desc) {}

RenderExtent UnlitRenderFeature::resolve_extent() const
{
    const auto& swapchain = m_desc.graphics.swapchain();
    const RenderExtent extent{swapchain.width(), swapchain.height()};
    if (!extent.is_valid())
        throw std::runtime_error("Invalid Unlit render extent");
    return extent;
}

void UnlitRenderFeature::create_output_resources(orendergraph::RenderGraph& rg)
{
    const auto create =
        [&](ScenePipelineImage& output, ogfx::Format format, ogfx::ImageUsage usage, ogfx::ImageAspect aspect)
    {
        ogfx::ImageDesc image{};
        image.width = m_extent.width;
        image.height = m_extent.height;
        image.format = format;
        image.usage = usage;

        if (!output.image.is_valid())
            output.image = rg.create_resource<ogfx::Image>(image);
        else if (!rg.replace_resource<ogfx::Image>(output.image, image))
            throw std::runtime_error("Failed to recreate Unlit image");
        else
            rg.reset_resource_state(output.image);

        ogfx::ImageViewDesc view{};
        view.image = rg.get_resource(output.image);
        view.aspect = aspect;
        if (!output.view.is_valid())
            output.view = rg.create_resource<ogfx::ImageView>(view);
        else if (!rg.replace_resource<ogfx::ImageView>(output.view, view))
            throw std::runtime_error("Failed to recreate Unlit image view");
        else
            rg.reset_resource_state(output.view);
    };

    create(m_color, ogfx::Format::RGBA8_UNORM,
           ogfx::ImageUsage::ColorAttachment | ogfx::ImageUsage::Storage | ogfx::ImageUsage::TransferSrc |
               ogfx::ImageUsage::Sampled,
           ogfx::ImageAspect::Color);
    create(m_depth, ogfx::Format::D32_FLOAT, ogfx::ImageUsage::DepthStencil | ogfx::ImageUsage::Sampled,
           ogfx::ImageAspect::Depth);
}

void UnlitRenderFeature::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    m_extent = resolve_extent();
    create_output_resources(rg);
    m_material_sampler = rg.create_resource<ogfx::Sampler>(ogfx::SamplerDesc{});
    m_material_sampler_ptr = rg.get_resource(m_material_sampler);
    m_bindings = std::make_unique<MaterialBindingCache>(rg.device(), m_desc.graphics.resource_allocator());

    // Position-only and textured shaders share the same pipeline layout
    ogfx::ShaderDesc vertex{};
    vertex.stage = ogfx::ShaderStage::Vertex;
    vertex.entry_point = "VSMain";
    vertex.bytecode =
        load_shader(std::filesystem::path("shaders") / ("unlit/unlit_textured.vert." OGRAPHICS_SHADER_FORMAT));
    m_textured_vertex = rg.get_or_create_object<ogfx::Shader>(vertex);

    ogfx::ShaderDesc fragment{};
    fragment.stage = ogfx::ShaderStage::Fragment;
    fragment.entry_point = "PSMain";
    fragment.bytecode =
        load_shader(std::filesystem::path("shaders") / ("unlit/unlit_textured.frag." OGRAPHICS_SHADER_FORMAT));
    m_textured_fragment = rg.get_or_create_object<ogfx::Shader>(fragment);

    m_node = rg.add_node<orendergraph::RasterContext>(
        "Unlit", [this](orendergraph::RenderGraph& graph, orendergraph::RasterContext::Desc& desc)
        { describe_pipeline(graph, desc); });
    m_node->set_execute([this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
                               orendergraph::RenderGraphNode<orendergraph::RasterContext>&) { execute(graph, cmd); });
}

void UnlitRenderFeature::describe_extent(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
{
    ogfx::FramebufferDesc framebuffer{};
    framebuffer.attachments = {rg.get_resource(m_color.view), rg.get_resource(m_depth.view)};
    framebuffer.width = m_extent.width;
    framebuffer.height = m_extent.height;
    desc.framebuffers_desc = {framebuffer};

    ogfx::Viewport viewport{};
    viewport.width = static_cast<float>(m_extent.width);
    viewport.height = static_cast<float>(m_extent.height);
    viewport.max_depth = 1.0f;
    desc.viewport.viewports = {viewport};
    ogfx::Scissor scissor{};
    scissor.width = m_extent.width;
    scissor.height = m_extent.height;
    desc.viewport.scissors = {scissor};
    desc.width = m_extent.width;
    desc.height = m_extent.height;
}

void UnlitRenderFeature::describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
{
    rg.write(m_color.image, ogfx::ImageState::RenderTarget, {ogfx::ImageAspect::Color}, ogfx::ImageState::RenderTarget,
             true);
    rg.write(m_depth.image, ogfx::ImageState::DepthStencil, {ogfx::ImageAspect::Depth}, ogfx::ImageState::DepthStencil,
             true);

    ogfx::RenderPassAttachmentDesc color{};
    color.format = ogfx::Format::RGBA8_UNORM;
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

    const std::filesystem::path shader_dir = "shaders";
    ogfx::ShaderDesc vertex{};
    vertex.stage = ogfx::ShaderStage::Vertex;
    vertex.entry_point = "VSMain";
    vertex.bytecode = load_shader(shader_dir / ("unlit/unlit.vert." OGRAPHICS_SHADER_FORMAT));
    desc.vertex_shader_desc = vertex;

    ogfx::ShaderDesc fragment{};
    fragment.stage = ogfx::ShaderStage::Fragment;
    fragment.entry_point = "PSMain";
    fragment.bytecode = load_shader(shader_dir / ("unlit/unlit.frag." OGRAPHICS_SHADER_FORMAT));
    desc.fragment_shader_desc = fragment;

    ogfx::InlineConstantRange constants{};
    constants.offset = 0;
    constants.size = sizeof(DrawConstants);
    constants.stages = ogfx::ShaderStageFlags::Vertex;
    ogfx::InlineConstantRange material_constants{};
    material_constants.offset = sizeof(DrawConstants);
    material_constants.size = sizeof(MaterialConstants);
    material_constants.stages = ogfx::ShaderStageFlags::Fragment;
    desc.inline_constants_ranges = {constants, material_constants};
    desc.resource_set_layouts_desc = {material_layout<OpaqueMaterial>()};

    desc.vertex_input = position_vertex_layout(standard_vertex_layout()).value();
    desc.input_assembly.topology = ogfx::PrimitiveTopology::TriangleList;
    desc.input_assembly.primitive_restart_enable = false;
    desc.rasterization.polygon_mode = ogfx::PolygonMode::Fill;
    desc.rasterization.cull_mode = ogfx::CullMode::None;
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
    desc.viewport.dynamic_viewport = false;
    desc.viewport.dynamic_scissor = false;
    desc.clear_values = {{.type = ogfx::ClearValueType::Color, .color = {0.12f, 0.13f, 0.15f, 1.0f}},
                         {.type = ogfx::ClearValueType::DepthStencil, .depth = 1.0f, .stencil = 0}};
    describe_extent(rg, desc);
}

void UnlitRenderFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    const auto extent = resolve_extent();
    if (extent == m_extent)
        return;

    auto& rg = ctx.render_graph();
    for (const auto& variant : m_variants)
        rg.release_object(variant.pipeline);
    m_variants.clear();

    m_extent = extent;
    create_output_resources(rg);
    auto& raster = m_node->context();
    auto& desc = m_node->descriptor();
    describe_extent(rg, desc);
    raster.create_framebuffers(rg, desc);
    raster.create_pipeline(rg, desc);
}

void UnlitRenderFeature::update(const SceneFrameContext& frame)
{
    m_desc.camera = frame.camera;
    m_desc.camera_type = frame.camera_type;
}

ScenePipelineOutput UnlitRenderFeature::output() const
{
    return {m_color, m_depth};
}

void UnlitRenderFeature::prepare(AssetUsageContext& usage)
{
    m_prepared.clear();
    m_bindings->collect();
    auto& assets = m_desc.graphics.assets();
    const auto& components = m_desc.components;
    const auto& context = m_node->context();
    const AssetRequest request{.priority = AssetPriority::Interactive, .allow_fallback = false};

    const auto prepare_mesh = [&](const Renderable& renderable, const Matrix4& model, const OpaqueRenderable* opaque)
    {
        const auto* metadata = assets.metadata(renderable.mesh);
        if (!metadata)
            return;
        auto input = position_vertex_layout(metadata->vertex_input);
        if (!input)
            return;
        const auto mesh = assets.acquire(renderable.mesh, usage, request);
        if (!mesh || !mesh.view->is_valid())
            return;

        PreparedDraw item{*mesh.view, model, std::move(*input)};
        if (opaque)
        {
            const auto handle = opaque->opaque_material(assets);
            if (const auto* material = assets.get(handle))
            {
                item.base_color = material->base_color_factor;
                item.alpha_mask = material->alpha_mask;
                item.alpha_cutoff = std::clamp(material->alpha_cutoff, 0.0f, 1.0f);

                // A missing or pending texture never prevents the mesh from rendering
                if (material->base_color_texture.is_valid())
                {
                    auto uv_input = textured_vertex_layout(metadata->vertex_input);
                    if (uv_input &&
                        std::all_of(uv_input->bindings.begin(), uv_input->bindings.end(), [&](const auto& binding)
                                    { return find_vertex_binding(item.mesh, binding.binding) != nullptr; }))
                    {
                        const auto resolved = assets.acquire(handle, usage, request);
                        if (resolved.usable())
                        {
                            item.material_set = bind_material<OpaqueMaterial>(*m_bindings, resolved,
                                                                              *context.resource_set_layouts.at(0),
                                                                              usage, m_material_sampler_ptr);
                            if (item.material_set)
                                item.vertex_input = std::move(*uv_input);
                        }
                    }
                }
            }
        }
        m_prepared.push_back(std::move(item));
    };

    for (Entity entity : components.entities_with<Transform>())
    {
        const auto derived = components.get_derived<Renderable>(entity);
        const auto* direct = components.get<Renderable>(entity);
        if (!direct && derived.empty())
            continue;
        const Matrix4 model = m_desc.transforms.get_world_matrix(entity);
        const auto opaque = components.get_derived<OpaqueRenderable>(entity);
        const auto prepare = [&](const Renderable* renderable)
        {
            // Match the exact base subobject, not the mesh handle: an entity
            // can have multiple renderables sharing a mesh but not a material
            const auto match = std::find_if(opaque.begin(), opaque.end(), [&](const OpaqueRenderable* value)
                                            { return static_cast<const Renderable*>(value) == renderable; });
            prepare_mesh(*renderable, model, match == opaque.end() ? nullptr : *match);
        };
        if (direct && std::find(derived.begin(), derived.end(), direct) == derived.end())
            prepare(direct);
        for (const Renderable* renderable : derived)
            prepare(renderable);
    }
}

ogfx::GraphicsPipeline* UnlitRenderFeature::get_pipeline(orendergraph::RenderGraph& rg,
                                                         const ogfx::VertexInputStateDesc& input, bool textured)
{
    auto& context = m_node->context();
    const auto& desc = m_node->descriptor();
    if (!textured && same_layout(desc.vertex_input, input))
        return context.pipeline;
    for (const auto& variant : m_variants)
        if (variant.textured == textured && same_layout(variant.vertex_input, input))
            return variant.pipeline;

    auto pipeline_desc = context.describe_pipeline(desc);
    pipeline_desc.vertex_input = input;
    if (textured)
    {
        pipeline_desc.vertex_shader = m_textured_vertex;
        pipeline_desc.fragment_shader = m_textured_fragment;
    }
    auto* pipeline = rg.get_or_create_object<ogfx::GraphicsPipeline>(pipeline_desc);
    m_variants.push_back({input, textured, pipeline});
    return pipeline;
}

void UnlitRenderFeature::execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    auto& context = m_node->context();
    DrawConstants constants{};
    constants.view_projection = make_render_view(m_desc.camera, m_desc.camera_type, m_desc.cameras).view_projection;
    ogfx::InlineConstantsInfo push{};
    push.layout = context.pipeline_layout;
    push.stages = ogfx::ShaderStageFlags::Vertex;
    push.offset = 0;
    push.size = sizeof(constants);
    push.data = &constants;

    ogfx::GraphicsPipeline* bound = nullptr;
    for (const auto& item : m_prepared)
    {
        const auto& mesh = item.mesh;
        if (!std::all_of(item.vertex_input.bindings.begin(), item.vertex_input.bindings.end(),
                         [&](const auto& binding) { return find_vertex_binding(mesh, binding.binding) != nullptr; }))
            continue;

        auto* pipeline = get_pipeline(rg, item.vertex_input, item.material_set != nullptr);
        if (pipeline != bound)
        {
            ogfx::PipelineBindInfo bind{};
            bind.pipeline = pipeline;
            cmd.bind_pipeline(bind);
            bound = pipeline;
        }
        constants.model = item.model;
        cmd.set_inline_constants(push);

        MaterialConstants material{};
        material.base_color = item.base_color;
        material.alpha_mask = item.alpha_mask ? 1u : 0u;
        material.alpha_cutoff = item.alpha_cutoff;

        ogfx::InlineConstantsInfo material_push{};
        material_push.layout = context.pipeline_layout;
        material_push.stages = ogfx::ShaderStageFlags::Fragment;
        material_push.offset = sizeof(DrawConstants);
        material_push.size = sizeof(material);
        material_push.data = &material;
        cmd.set_inline_constants(material_push);

        if (item.material_set)
        {
            ogfx::ResourceSetBindInfo binding{};
            binding.layout = context.pipeline_layout;
            binding.pipeline_type = ogfx::PipelineType::Graphics;
            binding.set_index = 0;
            binding.resource_set = const_cast<ogfx::ResourceSet*>(item.material_set);
            cmd.bind_resource_set(binding);
        }

        for (const auto& binding : item.vertex_input.bindings)
        {
            const auto* vertex = find_vertex_binding(mesh, binding.binding);
            ogfx::VertexBufferBindInfo vb{};
            vb.buffer = vertex->buffer;
            vb.binding = vertex->binding;
            vb.offset = vertex->offset;
            cmd.bind_vertex_buffer(vb);
        }

        if (mesh.is_indexed())
        {
            ogfx::IndexBufferBindInfo ib{};
            ib.buffer = mesh.index_buffer;
            ib.offset = mesh.index_offset;
            ib.index_type = mesh.index_type;
            cmd.bind_index_buffer(ib);
            ogfx::DrawIndexedInfo draw{};
            draw.index_count = mesh.index_count;
            cmd.draw_indexed(draw);
        }
        else
        {
            ogfx::DrawInfo draw{};
            draw.vertex_count = mesh.vertex_count;
            cmd.draw(draw);
        }
    }
}

} // namespace omega
