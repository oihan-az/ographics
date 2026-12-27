#include <omega_atmosphere_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <omega_atmosphere/features/environment/environment_map_gen.hpp>
#include <omega_atmosphere/resources/gpu_atmosphere_data.hpp>
#include <omega_ecs/component/component_system.hpp>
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
    Rayleigh,
    Mie,
    Transmittance
};

struct ViewConstants
{
    omega::Vector4 planet, scattering, settings;
    omega::Vector4 origin_mode, sun_direction, incident_light;
    omega::Vector4 horizontal, vertical;
};
static_assert(sizeof(ViewConstants) == 128);

struct AtmosphereVisualizationDesc
{
    omega::ScenePipelineImage color;
    const omega::EnvironmentMapGen& sky;
    omega::TransformSystem& transforms;
    std::function<omega::RenderView()> view;
};

class AtmosphereVisualization final : public orenderer::IRenderFeature
{
  public:
    explicit AtmosphereVisualization(const AtmosphereVisualizationDesc& desc) : m_desc(desc) {}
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
        if (!m_desc.sky.settings().enabled || !m_desc.sky.sun().is_valid())
        {
            ImGui::TextWrapped("Showing the scene. Enable Atmosphere and select a directional light.");
            return;
        }
        if (m_mode == Mode::Transmittance)
        {
            ImGui::TextDisabled("Black  0%%     White  100%%");
            return;
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Exposure");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::SliderFloat("##Exposure", &m_ev, -10.0f, 14.0f, "%+.1f EV", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Shared by both scattering views. Scene exposure is unchanged.");
    }

  private:
    orendergraph::ResourceWriteDesc image_descriptors() const;
    void execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context);
    AtmosphereVisualizationDesc m_desc;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
    Mode m_mode = Mode::None;
    float m_ev = 3.0f;
};

orendergraph::ResourceWriteDesc AtmosphereVisualization::image_descriptors() const
{
    orendergraph::ImageBinding color{};
    color.binding = 0;
    color.image_view = m_desc.color.view;
    color.image_state = ogfx::ImageState::Common;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;
    write.write_info.textures = {color};
    return write;
}

void AtmosphereVisualization::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    ogfx::DescriptorPoolDesc pool{};
    pool.max_sets = 1;
    pool.sizes = {{ogfx::ResourceType::StorageTexture, 1}};
    rg.get_resource_allocator().create_pool(pool);

    m_node = rg.add_node<orendergraph::ComputeContext>(
        "Atmosphere Visualization",
        [this](orendergraph::RenderGraph& graph, orendergraph::ComputeContext::Desc& desc)
        {
            graph.write(m_desc.color.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;
            desc.compute_shader_desc.entry_point = "CSMain";
            desc.compute_shader_desc.bytecode =
                load_shader(std::filesystem::path("shaders") / ("debug/atmosphere.comp." OGRAPHICS_SHADER_FORMAT));

            ogfx::ResourceSetLayoutDesc images{};
            images.bindings = {{0, ogfx::ResourceType::StorageTexture, 1, ogfx::ShaderStageFlags::Compute}};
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

    m_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                               orendergraph::RenderGraphNode<orendergraph::ComputeContext>& node)
                        { execute(cmd, node.context()); });
}

void AtmosphereVisualization::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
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

void AtmosphereVisualization::execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context)
{
    const auto& sky = m_desc.sky;
    if (m_mode == Mode::None || !sky.settings().enabled)
        return;

    const auto light = sky.sun();
    const auto* sun = light.is_valid() ? sky.components().get<omega::DirectionalLight>(light) : nullptr;
    if (!sun)
        return;

    const auto data = omega::gpu_atmosphere_data(sky.settings(), *sun, light, sky.camera(), m_desc.transforms);
    // Homogeneous far minus near gives a linear ray basis without dividing by the far-plane w
    const auto inv = omega::inverse(m_desc.view().view_projection);
    const auto ray = [&](const omega::Vector4& column)
    {
        return omega::Vector3(inv[2]) * column.w - omega::Vector3(column) * inv[2].w;
    };
    const auto center = ray(inv[3]);
    // Pack the center in three spare lanes to fit the 128-byte push constant budget
    ViewConstants constants{};
    constants.planet = data.planet;
    constants.scattering = data.scattering;
    constants.settings = data.settings;
    constants.origin_mode = omega::Vector4(omega::Vector3(data.camera_position), static_cast<float>(m_mode));
    constants.sun_direction = omega::Vector4(omega::Vector3(data.sun_direction), center.x);
    constants.incident_light = data.sun_radiance * std::exp2(m_ev);
    constants.horizontal = omega::Vector4(ray(inv[0]), center.y);
    constants.vertical = omega::Vector4(ray(inv[1]), center.z);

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

void register_atmosphere_visualizations(orenderer::RenderPipeline& pipeline, DebugVisualizationRegistry& registry,
                                        const omega::RenderDebugResources&, const omega::ScenePipelineOutput& output,
                                        const omega::ScenePipelineDesc& scene,
                                        const std::function<omega::RenderView()>& view,
                                        const std::function<omega::RenderViewPose()>&)
{
    const omega::EnvironmentMapGen* sky = nullptr;
    for (const auto& feature : pipeline.features())
    {
        sky = dynamic_cast<const omega::EnvironmentMapGen*>(feature.get());
        if (sky)
            break;
    }
    if (!sky)
        return;

    AtmosphereVisualizationDesc desc{output.color, *sky, scene.transforms, view};
    auto& feature = pipeline.add_feature<AtmosphereVisualization>(desc, "Atmosphere Visualization");
    const auto add = [&](Mode mode, const char* id, const char* name)
    {
        registry.register_visualization({id, name, "Atmosphere",
                                         [&feature, mode](bool enabled) { feature.select(mode, enabled); },
                                         [&feature]()
                                         {
                                             feature.draw_settings();
                                         }});
    };
    add(Mode::Rayleigh, "atmosphere.rayleigh", "Rayleigh Scattering");
    add(Mode::Mie, "atmosphere.mie", "Mie Scattering");
    add(Mode::Transmittance, "atmosphere.transmittance", "View Transmittance");
}

} // namespace omega_editor
