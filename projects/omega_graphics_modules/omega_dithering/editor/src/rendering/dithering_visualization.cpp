#include <omega_dithering_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <omega_dithering/features/post_processing/dithering_feature.hpp>
#include <omega_graphics/loader/loader.hpp>

#include <orenderer/render_pipeline.hpp>
#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/resource_allocator.hpp>

#include <imgui.h>

#include <cstdint>
#include <filesystem>

namespace omega_editor
{
namespace
{

constexpr uint32_t workgroup_size = 8;
enum class Mode : uint32_t
{
    None,
    Pattern,
    Compare
};

struct ViewConstants
{
    uint32_t mode, gradient;
    float split;
};
static_assert(sizeof(ViewConstants) == 12);

struct DitheringVisualizationDesc
{
    omega::ScenePipelineImage color;
    const omega::DitheringFeature& source;
};

class DitheringVisualization final : public orenderer::IRenderFeature
{
  public:
    explicit DitheringVisualization(const DitheringVisualizationDesc& desc) : m_desc(desc) {}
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
        if (m_mode == Mode::Pattern)
        {
            ImGui::TextWrapped(
                "Potential offset in 8-bit steps. Black is -0.5, gray is zero and white approaches +0.5.");
            return;
        }
        ImGui::Checkbox("Test gradient", &m_gradient);
        ImGui::SetItemTooltip("A horizontal gray ramp from code 24 to 40. View at native resolution.");
        ImGui::TextWrapped("Above the split is off. Below is on. This preview ignores the Inspector switch.");
        ImGui::SliderFloat("Split", &m_split, 0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    }

  private:
    orendergraph::ResourceWriteDesc image_descriptors() const;
    void execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context);
    DitheringVisualizationDesc m_desc;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
    Mode m_mode = Mode::None;
    bool m_gradient = false;
    float m_split = 0.5f;
};

orendergraph::ResourceWriteDesc DitheringVisualization::image_descriptors() const
{
    orendergraph::ImageBinding color{};
    color.binding = 0;
    color.image_view = m_desc.color.view;
    color.image_state = ogfx::ImageState::Common;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;
    orendergraph::ImageBinding input{};
    input.binding = 1;
    input.image_view = m_desc.source.input_image_view();
    input.image_state = ogfx::ImageState::ShaderRead;
    write.write_info.textures = {color, input};
    return write;
}

void DitheringVisualization::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    ogfx::DescriptorPoolDesc pool{};
    pool.max_sets = 1;
    pool.sizes = {{ogfx::ResourceType::StorageTexture, 1}, {ogfx::ResourceType::SampledTexture, 1}};
    rg.get_resource_allocator().create_pool(pool);

    m_node = rg.add_node<orendergraph::ComputeContext>(
        "Dithering Visualization",
        [this](orendergraph::RenderGraph& graph, orendergraph::ComputeContext::Desc& desc)
        {
            graph.read(m_desc.source.input_image(), ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Color});
            graph.write(m_desc.color.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;
            desc.compute_shader_desc.entry_point = "CSMain";
            desc.compute_shader_desc.bytecode =
                load_shader(std::filesystem::path("shaders") / ("debug/dithering_debug.comp." OGRAPHICS_SHADER_FORMAT));

            ogfx::ResourceSetLayoutDesc images{};
            constexpr auto stage = ogfx::ShaderStageFlags::Compute;
            images.bindings = {{0, ogfx::ResourceType::StorageTexture, 1, stage},
                               {1, ogfx::ResourceType::SampledTexture, 1, stage}};
            desc.resource_set_layouts_desc = {images};

            orendergraph::ResourceSetDesc set{};
            set.resource_set_layout_idx = 0;
            desc.resource_sets_desc.push_back(set);
            desc.resource_writes_desc.push_back(image_descriptors());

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

    m_node->set_execution_condition([this] { return m_mode != Mode::None; });
    m_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                               orendergraph::RenderGraphNode<orendergraph::ComputeContext>& node)
                        { execute(cmd, node.context()); });
}

void DitheringVisualization::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    auto& desc = m_node->descriptor();
    auto write = image_descriptors();
    desc.resource_writes_desc[0] = write;
    m_node->context().update_resource_set(rg, write);
    const auto* image = rg.get_resource(m_desc.color.image);
    desc.group_count_x = (image->width() + workgroup_size - 1) / workgroup_size;
    desc.group_count_y = (image->height() + workgroup_size - 1) / workgroup_size;
}

void DitheringVisualization::execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context)
{
    const ViewConstants constants{static_cast<uint32_t>(m_mode), m_gradient ? 1u : 0u, m_split};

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
    bind.resource_set = context.resource_sets[0];
    cmd.bind_resource_set(bind);
    const auto& desc = m_node->descriptor();
    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
}

} // namespace

void register_dithering_visualizations(orenderer::RenderPipeline& pipeline, DebugVisualizationRegistry& registry,
                                       const omega::RenderDebugResources&, const omega::ScenePipelineOutput& output,
                                       const omega::ScenePipelineDesc&, const std::function<omega::RenderView()>&,
                                       const std::function<omega::RenderViewPose()>&)
{
    const omega::DitheringFeature* source = nullptr;
    for (const auto& f : pipeline.features())
    {
        if (auto* candidate = dynamic_cast<const omega::DitheringFeature*>(f.get());
            candidate && candidate->out_image() == output.color.image)
        {
            source = candidate;
            break;
        }
    }
    if (!source)
        return;

    DitheringVisualizationDesc desc{output.color, *source};
    auto& feature = pipeline.add_feature<DitheringVisualization>(desc, "Dithering Visualization");
    const auto add = [&](Mode mode, const char* id, const char* name)
    {
        registry.register_visualization({id, name, "Dithering",
                                         [&feature, mode](bool enabled) { feature.select(mode, enabled); },
                                         [&feature]()
                                         {
                                             feature.draw_settings();
                                         }});
    };
    add(Mode::Pattern, "dithering.pattern", "Noise Pattern");
    add(Mode::Compare, "dithering.compare", "Dithering Off / On");
}

} // namespace omega_editor
