#include <omega_tone_mapping_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <ogfx/buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/access_flags.hpp>
#include <ogfx/pipeline_stage.hpp>
#include <omega_tone_mapping/features/post_processing/auto_exposure_feature.hpp>
#include <omega_tone_mapping/features/post_processing/tone_mapping_feature.hpp>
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
    Limits,
    Compare,
    Clipping
};

struct ViewConstants
{
    uint32_t mode;
    float compensation, split, gray;
    float minimum, maximum, padding[2];
};
static_assert(sizeof(ViewConstants) == 32);

struct ToneMappingVisualizationDesc
{
    omega::ScenePipelineImage color;
    const omega::AutoExposureFeature& meter;
    const omega::ToneMappingFeature& tone;
};

class ToneMappingVisualization final : public orenderer::IRenderFeature
{
  public:
    explicit ToneMappingVisualization(const ToneMappingVisualizationDesc& desc) : m_desc(desc) {}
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
        if (m_mode == Mode::Limits)
            ImGui::TextWrapped(
                "Per-pixel exposure needed for middle gray. Red falls below the minimum, blue exceeds the maximum. The meter uses one histogram for the whole frame.");
        else if (m_mode == Mode::Compare)
        {
            ImGui::TextWrapped(
                "Left shows exposed RGB clipped to display range. Right shows ACES. Both use the same exposure and sRGB transfer.");
            ImGui::SliderFloat("Split", &m_split, 0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        }
        else
            ImGui::TextWrapped(
                "Before dithering, red marks any channel at white, blue any channel at black, and magenta both.");
    }

  private:
    orendergraph::ResourceWriteDesc image_descriptors() const;
    void execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context);
    ToneMappingVisualizationDesc m_desc;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
    Mode m_mode = Mode::None;
    float m_split = 0.5f;
};

orendergraph::ResourceWriteDesc ToneMappingVisualization::image_descriptors() const
{
    orendergraph::ImageBinding color{};
    color.binding = 0;
    color.image_view = m_desc.color.view;
    color.image_state = ogfx::ImageState::Common;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;
    const auto sampled = [](uint32_t slot, auto view)
    {
        orendergraph::ImageBinding image{};
        image.binding = slot;
        image.image_view = view;
        image.image_state = ogfx::ImageState::ShaderRead;
        return image;
    };
    write.write_info.textures = {color, sampled(1, m_desc.tone.input_image_view()),
                                 sampled(2, m_desc.tone.out_image_view())};
    orendergraph::BufferBinding exposure{};
    exposure.binding = 3;
    exposure.buffer = m_desc.tone.exposure_buffer();
    exposure.offset = 0;
    exposure.range = sizeof(float);
    write.write_info.buffers.push_back(exposure);
    return write;
}

void ToneMappingVisualization::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    ogfx::DescriptorPoolDesc pool{};
    pool.max_sets = 1;
    pool.sizes = {{ogfx::ResourceType::StorageTexture, 1},
                  {ogfx::ResourceType::SampledTexture, 2},
                  {ogfx::ResourceType::StorageBuffer, 1}};
    rg.get_resource_allocator().create_pool(pool);

    m_node = rg.add_node<orendergraph::ComputeContext>(
        "Tone Mapping Visualization",
        [this](orendergraph::RenderGraph& graph, orendergraph::ComputeContext::Desc& desc)
        {
            graph.read(m_desc.tone.input_image(), ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Color});
            graph.read(m_desc.tone.out_image(), ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Color});
            graph.read(m_desc.tone.exposure_buffer(),
                       {ogfx::AccessFlags::ShaderRead, ogfx::PipelineStage::ComputeShader});
            graph.write(m_desc.color.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;
            desc.compute_shader_desc.entry_point = "CSMain";
            desc.compute_shader_desc.bytecode = load_shader(std::filesystem::path("shaders") /
                                                            ("debug/tone_mapping_debug.comp." OGRAPHICS_SHADER_FORMAT));

            ogfx::ResourceSetLayoutDesc images{};
            constexpr auto stage = ogfx::ShaderStageFlags::Compute;
            images.bindings = {{0, ogfx::ResourceType::StorageTexture, 1, stage},
                               {1, ogfx::ResourceType::SampledTexture, 1, stage},
                               {2, ogfx::ResourceType::SampledTexture, 1, stage},
                               {3, ogfx::ResourceType::StorageBuffer, 1, stage}};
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

void ToneMappingVisualization::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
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

void ToneMappingVisualization::execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context)
{
    const auto& s = m_desc.meter.settings();
    ViewConstants constants{static_cast<uint32_t>(m_mode),
                            m_desc.tone.exposure(),
                            m_split,
                            s.middle_gray,
                            s.min_exposure,
                            s.max_exposure,
                            {}};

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

void register_tone_mapping_visualizations(orenderer::RenderPipeline& pipeline, DebugVisualizationRegistry& registry,
                                          const omega::RenderDebugResources&, const omega::ScenePipelineOutput& output,
                                          const omega::ScenePipelineDesc&, const std::function<omega::RenderView()>&,
                                          const std::function<omega::RenderViewPose()>&)
{
    const omega::AutoExposureFeature* meter = nullptr;
    const omega::ToneMappingFeature* tone = nullptr;
    for (const auto& f : pipeline.features())
    {
        if (auto* a = dynamic_cast<const omega::AutoExposureFeature*>(f.get()))
            meter = a;
        if (auto* t = dynamic_cast<const omega::ToneMappingFeature*>(f.get()))
            tone = t;
    }
    if (!meter || !tone)
        return;

    ToneMappingVisualizationDesc desc{output.color, *meter, *tone};
    auto& feature = pipeline.add_feature<ToneMappingVisualization>(desc, "Tone Mapping Visualization");
    const auto add = [&](Mode mode, const char* id, const char* name)
    {
        registry.register_visualization({id, name, "Tone Mapping",
                                         [&feature, mode](bool enabled) { feature.select(mode, enabled); },
                                         [&feature]()
                                         {
                                             feature.draw_settings();
                                         }});
    };
    add(Mode::Limits, "tone_mapping.limits", "Exposure Limits");
    add(Mode::Compare, "tone_mapping.compare", "Before / After ACES");
    add(Mode::Clipping, "tone_mapping.clipping", "Output Clipping");
}

} // namespace omega_editor
