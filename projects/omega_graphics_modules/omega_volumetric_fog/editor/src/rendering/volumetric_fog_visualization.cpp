#include <omega_volumetric_fog_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <ogfx/sampler.hpp>
#include <omega_volumetric_fog/features/volumetric/volumetric_fog_feature.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector4.hpp>
#include <ogfx/image.hpp>
#include <algorithm>
#include <omega_graphics/loader/loader.hpp>

#include <orenderer/render_pipeline.hpp>
#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/resource_allocator.hpp>

#include <imgui.h>

#include <cmath>
#include <filesystem>

namespace omega_editor
{
namespace
{

constexpr uint32_t workgroup_size = 8;
enum class Mode : uint32_t
{
    None,
    Injected,
    Extinction,
    Temporal,
    Difference,
    Filtered,
    Integrated,
    Transmittance
};

struct ViewConstants
{
    omega::Matrix4 inverse_view_projection;
    omega::Vector4 position, forward, options, filtering;
};
static_assert(sizeof(ViewConstants) == 128);

struct FogVisualizationDesc
{
    omega::ScenePipelineImage color, depth;
    const omega::VolumetricFogFeature& fog;
    omega::GraphicsSystem& graphics;
    std::function<omega::RenderView()> view;
    std::function<omega::RenderViewPose()> pose;
};

class FogVisualization final : public orenderer::IRenderFeature
{
  public:
    explicit FogVisualization(const FogVisualizationDesc& desc) : m_desc(desc) {}
    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    void select(Mode mode, bool enabled)
    {
        if (enabled)
            m_mode = mode;
        else if (mode == m_mode)
            m_mode = Mode::None;
    }

    void draw_settings()
    {
        const auto& settings = m_desc.fog.settings();
        if (!settings.enabled)
        {
            ImGui::TextWrapped("Enable Volumetric Fog to inspect its volumes.");
            return;
        }
        const auto size = m_desc.fog.grid_size();
        ImGui::TextDisabled("%u x %u x %u froxels", size.width, size.height, size.depth);
        ImGui::RadioButton("Scene depth", &m_fixed, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Fixed slice", &m_fixed, 1);
        if (m_fixed)
        {
            m_slice = slice_index();
            if (size.depth > 1)
                ImGui::SliderInt("Slice", &m_slice, 0, int(size.depth) - 1, "%d", ImGuiSliderFlags_AlwaysClamp);
            else
                ImGui::TextDisabled("Slice 0");
        }
        if (m_mode == Mode::Transmittance)
            ImGui::TextDisabled("Black is opaque. White is clear.");
        else if (m_mode == Mode::Extinction)
            ImGui::TextWrapped("White corresponds to the configured medium extinction.");
        else
            ImGui::SliderFloat("Preview exposure", &m_ev, -14.f, 14.f, "%+.1f EV", ImGuiSliderFlags_AlwaysClamp);
        if (m_mode == Mode::Difference)
            ImGui::TextWrapped("Absolute difference between injected and temporally resolved scattering.");
        if ((m_mode == Mode::Temporal || m_mode == Mode::Difference) && !settings.temporal.enabled)
            ImGui::TextDisabled("Temporal filtering is disabled.");
    }

  private:
    int slice_index() const { return std::clamp(m_slice, 0, std::max(0, int(m_desc.fog.grid_size().depth) - 1)); }
    orendergraph::ResourceWriteDesc image_descriptors(uint32_t frame) const;
    void execute(orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context);
    FogVisualizationDesc m_desc;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
    Mode m_mode = Mode::None;
    float m_ev = 0.f;
    int m_fixed = 0;
    int m_slice = 0;
    orendergraph::ResourceHandle<ogfx::Sampler> m_sampler;
};

orendergraph::ResourceWriteDesc FogVisualization::image_descriptors(uint32_t frame) const
{
    orendergraph::ImageBinding color{};
    color.binding = 0;
    color.image_view = m_desc.color.view;
    color.image_state = ogfx::ImageState::Common;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = frame;
    const auto sampled = [](uint32_t slot, auto view)
    {
        orendergraph::ImageBinding image{};
        image.binding = slot;
        image.image_view = view;
        image.image_state = ogfx::ImageState::ShaderRead;
        return image;
    };
    const auto& fog = m_desc.fog;
    write.write_info.textures = {color, sampled(1, m_desc.depth.view), sampled(2, fog.raw_scattering_volume().view),
                                 sampled(3, fog.history_volume().view), sampled(4, fog.integrated_volume().view)};
    orendergraph::SamplerBinding sampler{};
    sampler.binding = 5;
    sampler.sampler = m_sampler;
    write.write_info.samplers = {sampler};
    return write;
}

void FogVisualization::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    ogfx::DescriptorPoolDesc pool{};
    const uint32_t frames = m_desc.graphics.max_frames_in_flight();
    pool.max_sets = frames;
    pool.sizes = {{ogfx::ResourceType::StorageTexture, frames},
                  {ogfx::ResourceType::SampledTexture, 4u * frames},
                  {ogfx::ResourceType::Sampler, frames}};
    ogfx::SamplerDesc sampler{};
    sampler.min_filter = sampler.mag_filter = ogfx::Filter::Linear;
    sampler.address_u = sampler.address_v = sampler.address_w = ogfx::AddressMode::ClampToEdge;
    sampler.mip_filter = ogfx::MipmapFilter::Linear;
    sampler.max_lod = ogfx::LOD_CLAMP_NONE;
    m_sampler = rg.create_resource<ogfx::Sampler>(sampler);
    rg.get_resource_allocator().create_pool(pool);

    m_node = rg.add_node<orendergraph::ComputeContext>(
        "Volumetric Fog Visualization",
        [this, frames](orendergraph::RenderGraph& graph, orendergraph::ComputeContext::Desc& desc)
        {
            graph.read(m_desc.depth.image, ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Depth});
            graph.read(m_desc.fog.raw_scattering_volume().image, ogfx::ImageState::ShaderRead);
            graph.read(m_desc.fog.integrated_volume().image, ogfx::ImageState::ShaderRead);
            // The fog feature transitions its ping-pong images manually
            graph.write(m_desc.color.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;
            desc.compute_shader_desc.entry_point = "CSMain";
            desc.compute_shader_desc.bytecode =
                load_shader(std::filesystem::path("shaders") / ("debug/volumetric_fog.comp." OGRAPHICS_SHADER_FORMAT));

            ogfx::ResourceSetLayoutDesc images{};
            constexpr auto stage = ogfx::ShaderStageFlags::Compute;
            images.bindings = {
                {0, ogfx::ResourceType::StorageTexture, 1, stage}, {1, ogfx::ResourceType::SampledTexture, 1, stage},
                {2, ogfx::ResourceType::SampledTexture, 1, stage}, {3, ogfx::ResourceType::SampledTexture, 1, stage},
                {4, ogfx::ResourceType::SampledTexture, 1, stage}, {5, ogfx::ResourceType::Sampler, 1, stage}};
            desc.resource_set_layouts_desc = {images};

            orendergraph::ResourceSetDesc set{};
            set.resource_set_layout_idx = 0;
            for (uint32_t frame = 0; frame < frames; ++frame)
            {
                desc.resource_sets_desc.push_back(set);
                desc.resource_writes_desc.push_back(image_descriptors(frame));
            }

            ogfx::InlineConstantRange constants{};
            constants.offset = 0;
            constants.size = sizeof(ViewConstants);
            constants.stages = ogfx::ShaderStageFlags::Compute;
            desc.inline_constants_ranges.push_back(constants);

            const auto* image = graph.get_resource(m_desc.color.image);
            desc.group_count_x = (image->width() + workgroup_size - 1) / workgroup_size;
            desc.group_count_y = (image->height() + workgroup_size - 1) / workgroup_size;
            desc.group_count_z = 1;
        });

    rg.add_explicit_dependency(m_desc.fog.composition_node(), m_node);
    m_node->set_execution_condition([this] { return m_mode != Mode::None && m_desc.fog.settings().enabled; });
    m_node->set_execute([this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
                               orendergraph::RenderGraphNode<orendergraph::ComputeContext>& node)
                        { execute(graph, cmd, node.context()); });
}

void FogVisualization::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    auto& desc = m_node->descriptor();
    const auto* image = rg.get_resource(m_desc.color.image);
    desc.group_count_x = (image->width() + workgroup_size - 1) / workgroup_size;
    desc.group_count_y = (image->height() + workgroup_size - 1) / workgroup_size;
}

void FogVisualization::execute(orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
                               orendergraph::ComputeContext& context)
{
    const auto& settings = m_desc.fog.settings();
    // Composition advances history, so history_volume() now holds this frame's resolve
    // Refresh only the available frame's set, including any views replaced by a grid resize
    const uint32_t frame = m_desc.graphics.current_frame();
    const auto write = image_descriptors(frame);
    m_node->descriptor().resource_writes_desc[frame] = write;
    context.update_resource_set(graph, write);

    const auto pose = m_desc.pose();
    const auto& filter = settings.spatial_filter;
    ViewConstants constants{};
    constants.inverse_view_projection = omega::inverse(m_desc.view().view_projection);
    constants.position = omega::Vector4(pose.position, settings.grid.max_distance);
    constants.forward = omega::Vector4(pose.forward, settings.grid.depth_distribution);
    constants.options = omega::Vector4(float(m_mode), m_fixed ? float(slice_index()) : -1.f, std::exp2(m_ev),
                                       settings.medium.extinction);
    constants.filtering =
        omega::Vector4(filter.strength, filter.axis_scale.x, filter.axis_scale.y, filter.axis_scale.z);

    ogfx::InlineConstantsInfo push{};
    push.layout = context.pipeline_layout;
    push.stages = ogfx::ShaderStageFlags::Compute;
    push.offset = 0;
    push.size = sizeof(constants);
    push.data = &constants;
    cmd.set_inline_constants(push);

    ogfx::ResourceSetBindInfo bind{};
    bind.layout = context.pipeline_layout;
    bind.pipeline_type = ogfx::PipelineType::Compute;
    bind.set_index = 0;
    bind.resource_set = context.resource_sets[frame];
    cmd.bind_resource_set(bind);
    const auto& desc = m_node->descriptor();
    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
}

} // namespace

void register_fog_visualizations(orenderer::RenderPipeline& pipeline, DebugVisualizationRegistry& registry,
                                 const omega::RenderDebugResources&, const omega::ScenePipelineOutput& output,
                                 const omega::ScenePipelineDesc& scene, const std::function<omega::RenderView()>& view,
                                 const std::function<omega::RenderViewPose()>& pose)
{
    if (!output.depth)
        return;
    const omega::VolumetricFogFeature* fog = nullptr;
    for (const auto& candidate : pipeline.features())
    {
        fog = dynamic_cast<const omega::VolumetricFogFeature*>(candidate.get());
        if (fog)
            break;
    }
    if (!fog)
        return;
    FogVisualizationDesc desc{output.color, *output.depth, *fog, scene.graphics, view, pose};
    auto& feature = pipeline.add_feature<FogVisualization>(desc, "Volumetric Fog Visualization");
    const auto add = [&](Mode mode, const char* id, const char* name)
    {
        registry.register_visualization({id, name, "Volumetric Fog",
                                         [&feature, mode](bool enabled) { feature.select(mode, enabled); },
                                         [&feature]()
                                         {
                                             feature.draw_settings();
                                         }});
    };
    add(Mode::Extinction, "fog.extinction", "Extinction");
    add(Mode::Injected, "fog.injected", "Injected Scattering");
    add(Mode::Temporal, "fog.temporal", "Temporal Scattering");
    add(Mode::Difference, "fog.difference", "Temporal Difference");
    add(Mode::Filtered, "fog.filtered", "Spatially Filtered Scattering");
    add(Mode::Integrated, "fog.integrated", "Integrated Scattering");
    add(Mode::Transmittance, "fog.transmittance", "Transmittance");
}

} // namespace omega_editor
