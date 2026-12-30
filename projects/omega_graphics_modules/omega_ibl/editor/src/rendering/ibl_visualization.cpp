#include <omega_ibl_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <ogfx/sampler.hpp>
#include <omega_ibl/features/environment/irradiance_map_gen.hpp>
#include <omega_ibl/features/environment/environment_prefilter_feature.hpp>
#include <omega_ibl/features/environment/brdf_lut_gen.hpp>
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
    Irradiance,
    Prefilter,
    Brdf
};

struct ViewConstants
{
    omega::Vector4 center_mode, horizontal_exposure, vertical_roughness, options;
};
static_assert(sizeof(ViewConstants) == 64);

struct IblVisualizationDesc
{
    omega::ScenePipelineImage color;
    const omega::IrradianceMapGen& diffuse;
    const omega::EnvironmentPrefilterFeature& specular;
    const omega::BrdfLutGen& lut;
    std::function<omega::RenderView()> view;
};

class IblVisualization final : public orenderer::IRenderFeature
{
  public:
    explicit IblVisualization(const IblVisualizationDesc& desc) : m_desc(desc) {}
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
        if (m_mode == Mode::Brdf)
        {
            ImGui::RadioButton("Scale (A)", &m_channel, 0);
            ImGui::SameLine();
            ImGui::RadioButton("Bias (B)", &m_channel, 1);
            ImGui::TextDisabled("X   N dot V     Y   Roughness");
            ImGui::TextDisabled("Black  0     White  1");
            return;
        }
        const bool specular = m_mode == Mode::Prefilter;
        const auto& settings = m_desc.diffuse.settings();
        if (!settings.enabled)
            ImGui::TextWrapped("IBL is disabled. Both lighting maps are black.");
        else if ((specular ? settings.specular_intensity : settings.diffuse_intensity) == 0.f)
            ImGui::TextWrapped("This map has zero intensity.");

        ImGui::RadioButton("Cubemap", &m_projection, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Sphere", &m_projection, 1);
        if (m_projection)
            ImGui::TextDisabled(specular ? "White metal" : "White dielectric");
        const auto slider = [](const char* label, float& value, float lo, float hi, const char* format)
        {
            ImGui::PushID(label);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(label);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(-1.f);
            ImGui::SliderFloat("##value", &value, lo, hi, format, ImGuiSliderFlags_AlwaysClamp);
            ImGui::PopID();
        };
        if (specular)
        {
            slider("Roughness", m_roughness, 0.f, 1.f, "%.2f");
            ImGui::TextDisabled("Mip %.2f of %u", m_roughness * m_last_mip, m_last_mip);
        }
        slider("Exposure", m_ev, -14.f, 14.f, "%+.1f EV");
        ImGui::SetItemTooltip("Preview only. Scene exposure and IBL settings are unchanged.");
    }

  private:
    orendergraph::ResourceWriteDesc image_descriptors() const;
    void execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context);
    IblVisualizationDesc m_desc;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
    Mode m_mode = Mode::None;
    float m_ev = 0.f;
    float m_roughness = 0.35f;
    int m_projection = 0;
    int m_channel = 0;
    uint32_t m_last_mip = 0;
    orendergraph::ResourceHandle<ogfx::Sampler> m_sampler;
};

orendergraph::ResourceWriteDesc IblVisualization::image_descriptors() const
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
    write.write_info.textures = {color, sampled(1, m_desc.diffuse.irradiance_map_view()),
                                 sampled(2, m_desc.specular.out_image_view()), sampled(3, m_desc.lut.brdf_lut_view())};
    orendergraph::SamplerBinding sampler{};
    sampler.binding = 4;
    sampler.sampler = m_sampler;
    write.write_info.samplers = {sampler};
    return write;
}

void IblVisualization::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    ogfx::DescriptorPoolDesc pool{};
    pool.max_sets = 1;
    pool.sizes = {{ogfx::ResourceType::StorageTexture, 1},
                  {ogfx::ResourceType::SampledTexture, 3},
                  {ogfx::ResourceType::Sampler, 1}};
    ogfx::SamplerDesc sampler{};
    sampler.address_u = sampler.address_v = sampler.address_w = ogfx::AddressMode::ClampToEdge;
    sampler.mip_filter = ogfx::MipmapFilter::Linear;
    sampler.max_lod = ogfx::LOD_CLAMP_NONE;
    m_sampler = rg.create_resource<ogfx::Sampler>(sampler);
    m_last_mip = rg.get_resource(m_desc.specular.out_image())->mip_levels() - 1;
    rg.get_resource_allocator().create_pool(pool);

    m_node = rg.add_node<orendergraph::ComputeContext>(
        "IBL Visualization",
        [this](orendergraph::RenderGraph& graph, orendergraph::ComputeContext::Desc& desc)
        {
            graph.read(m_desc.diffuse.irradiance_map(), ogfx::ImageState::ShaderRead);
            graph.read(m_desc.specular.out_image(), ogfx::ImageState::ShaderRead);
            graph.read(m_desc.lut.brdf_lut(), ogfx::ImageState::ShaderRead);
            graph.write(m_desc.color.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;
            desc.compute_shader_desc.entry_point = "CSMain";
            desc.compute_shader_desc.bytecode =
                load_shader(std::filesystem::path("shaders") / ("debug/ibl.comp." OGRAPHICS_SHADER_FORMAT));

            ogfx::ResourceSetLayoutDesc images{};
            constexpr auto stage = ogfx::ShaderStageFlags::Compute;
            images.bindings = {{0, ogfx::ResourceType::StorageTexture, 1, stage},
                               {1, ogfx::ResourceType::SampledTexture, 1, stage},
                               {2, ogfx::ResourceType::SampledTexture, 1, stage},
                               {3, ogfx::ResourceType::SampledTexture, 1, stage},
                               {4, ogfx::ResourceType::Sampler, 1, stage}};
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

void IblVisualization::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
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

void IblVisualization::execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context)
{
    // Homogeneous far minus near gives a linear ray basis without dividing by the far-plane w
    const auto inv = omega::inverse(m_desc.view().view_projection);
    const auto ray = [&](const omega::Vector4& column)
    {
        return omega::Vector3(inv[2]) * column.w - omega::Vector3(column) * inv[2].w;
    };
    const auto center = ray(inv[3]);
    ViewConstants constants{};
    constants.center_mode = omega::Vector4(center, static_cast<float>(m_mode));
    constants.horizontal_exposure = omega::Vector4(ray(inv[0]), std::exp2(m_ev));
    constants.vertical_roughness = omega::Vector4(ray(inv[1]), m_roughness);
    constants.options = omega::Vector4(static_cast<float>(m_projection), static_cast<float>(m_channel),
                                       static_cast<float>(m_last_mip), 0.f);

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

void register_ibl_visualizations(orenderer::RenderPipeline& pipeline, DebugVisualizationRegistry& registry,
                                 const omega::RenderDebugResources&, const omega::ScenePipelineOutput& output,
                                 const omega::ScenePipelineDesc&, const std::function<omega::RenderView()>& view,
                                 const std::function<omega::RenderViewPose()>&)
{
    const omega::IrradianceMapGen* diffuse = nullptr;
    const omega::EnvironmentPrefilterFeature* specular = nullptr;
    const omega::BrdfLutGen* lut = nullptr;
    for (const auto& feature : pipeline.features())
    {
        if (auto* f = dynamic_cast<const omega::IrradianceMapGen*>(feature.get()))
            diffuse = f;
        if (auto* f = dynamic_cast<const omega::EnvironmentPrefilterFeature*>(feature.get()))
            specular = f;
        if (auto* f = dynamic_cast<const omega::BrdfLutGen*>(feature.get()))
            lut = f;
    }
    if (!diffuse || !specular || !lut)
        return;

    IblVisualizationDesc desc{output.color, *diffuse, *specular, *lut, view};
    auto& feature = pipeline.add_feature<IblVisualization>(desc, "IBL Visualization");
    const auto add = [&](Mode mode, const char* id, const char* name)
    {
        registry.register_visualization({id, name, "IBL",
                                         [&feature, mode](bool enabled) { feature.select(mode, enabled); },
                                         [&feature]()
                                         {
                                             feature.draw_settings();
                                         }});
    };
    add(Mode::Irradiance, "ibl.irradiance", "Diffuse Irradiance");
    add(Mode::Prefilter, "ibl.prefilter", "Prefiltered Environment");
    add(Mode::Brdf, "ibl.brdf_lut", "BRDF Integration LUT");
}

} // namespace omega_editor
