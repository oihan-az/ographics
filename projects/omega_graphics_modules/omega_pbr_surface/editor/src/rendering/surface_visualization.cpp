#include <omega_pbr_surface_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <ogfx/sampler.hpp>
#include <omega_pbr_surface/features/geometry/pbr_opaque_feature.hpp>
#include <omega_graphics/loader/loader.hpp>

#include <orenderer/render_pipeline.hpp>
#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/resource_allocator.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_lights/lighting/point_light.hpp>
#include <omega_lights/lighting/spot_light.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>
#include <optional>
#include <string>

#include <imgui.h>

#include <cmath>
#include <cstdint>
#include <filesystem>

namespace omega_editor
{
namespace
{

constexpr uint32_t workgroup_size = 8;

class SurfaceLightPicker
{
    struct Choice
    {
        omega::Entity entity;
        uint32_t kind;
    };

    std::optional<Choice> m_selected;

    template <typename Light, typename Shadow, typename Visit>
    bool visit_type(omega::ComponentSystem& components, uint32_t kind, bool shadow, bool selected_only,
                    Visit& visit) const
    {
        if ((selected_only && (!m_selected || m_selected->kind != kind)) || !components.has_storage<Light>() ||
            (shadow && !components.has_storage<Shadow>()))
            return false;

        const auto& storage = components.get_storage<Light>();
        const auto eligible = [&](omega::Entity entity)
        {
            return !shadow || components.get<Shadow>(entity) != nullptr;
        };
        if (selected_only)
        {
            const auto entity = m_selected->entity;
            if (!storage.contains(entity) || !eligible(entity))
                return false;
            return visit(*m_selected, static_cast<uint32_t>(storage.get_index(entity)));
        }

        for (uint32_t i = 0; i < storage.size(); ++i)
        {
            const auto entity = storage.entity_at(i);
            if (eligible(entity) && visit(Choice{entity, kind}, i))
                return true;
        }
        return false;
    }

    template <typename Visit>
    bool visit_lights(omega::ComponentSystem& components, bool shadow, bool selected_only, Visit visit) const
    {
        return visit_type<omega::DirectionalLight, omega::DirectionalShadow>(components, 0, shadow, selected_only,
                                                                             visit) ||
               visit_type<omega::PointLight, omega::PointShadow>(components, 1, shadow, selected_only, visit) ||
               visit_type<omega::SpotLight, omega::SpotShadow>(components, 2, shadow, selected_only, visit);
    }

    void validate(omega::ComponentSystem& components, bool shadow)
    {
        if (m_selected && !visit_lights(components, shadow, true, [](Choice, uint32_t) { return true; }))
            m_selected.reset();
    }

  public:
    void draw(omega::ComponentSystem& components, bool shadow)
    {
        validate(components, shadow);
        const auto label = [&](Choice choice) -> std::string
        {
            constexpr const char* types[] = {"Directional", "Point", "Spot"};
            return std::string(omega::entity_display_name(choice.entity, components)) + " (" + types[choice.kind] + ")";
        };
        const std::string preview = m_selected ? label(*m_selected) : "Automatic";
        ImGui::SetNextItemWidth(200.0f);
        if (ImGui::BeginCombo("Light##PbrSurfaceLight", preview.c_str()))
        {
            if (ImGui::Selectable("Automatic", !m_selected))
                m_selected.reset();
            bool any = false;
            visit_lights(components, shadow, false,
                         [&](Choice choice, uint32_t index)
                         {
                             any = true;
                             ImGui::PushID(static_cast<int>(choice.kind));
                             ImGui::PushID(static_cast<int>(index));
                             const bool selected =
                                 m_selected && m_selected->entity == choice.entity && m_selected->kind == choice.kind;
                             if (ImGui::Selectable(label(choice).c_str(), selected))
                                 m_selected = choice;
                             ImGui::PopID();
                             ImGui::PopID();
                             return false;
                         });
            if (!any)
                ImGui::TextDisabled(shadow ? "No lights with matching shadows" : "No lights in scene");
            ImGui::EndCombo();
        }
    }

    uint32_t key(omega::ComponentSystem& components, uint32_t mode)
    {
        if (mode < 14u)
            return mode;
        const bool shadow = mode == 17u;
        // Resolve against current storage every draw, including when the settings UI is closed
        // Kind 3 matches no light loop and leaves an empty selection black
        uint32_t result = mode | (3u << 8);
        const auto encode = [&](Choice choice, uint32_t index)
        {
            if (index >= (1u << 22))
                return false;
            result = mode | (choice.kind << 8) | (index << 10);
            return true;
        };
        if (!m_selected || !visit_lights(components, shadow, true, encode))
        {
            m_selected.reset();
            visit_lights(components, shadow, false, encode);
        }
        return result;
    }
};

struct SurfaceViewDesc
{
    omega::ScenePipelineImage color;
    const omega::PbrOpaqueRenderFeature& source;
    omega::ComponentSystem& components;
};

class SurfaceCapture final : public omega::PbrOpaqueRenderFeature
{
  public:
    explicit SurfaceCapture(const SurfaceViewDesc& desc)
        : PbrOpaqueRenderFeature(capture_desc(desc.source)), m_source(desc.source), m_components(desc.components)
    {
    }

    void set_mode(uint32_t mode) { m_mode = mode; }
    void draw_light_picker() { m_picker.draw(m_components, m_mode == 17u); }

  private:
    static omega::PbrOpaqueRenderFeatureDesc capture_desc(const omega::PbrOpaqueRenderFeature& source)
    {
        auto desc = pass_desc(source);
        desc.clear_color = omega::Vector4(0.f, 0.f, 0.f, 1.f);
        return desc;
    }

    bool uses_gbuffer() const override { return false; }
    const char* pass_name() const override { return "PBR Surface Capture"; }
    const char* fragment_shader() const override { return "debug/pbr_surface.frag." OGRAPHICS_SHADER_FORMAT; }

    void execute(ogfx::CommandBuffer& cmd) override
    {
        auto key = m_picker.key(m_components, m_mode);
        if (!key)
            return;
        push_frame_constants(cmd, m_source);
        bind_frame_sets(cmd);

        // FragmentConstants starts at byte 128. Its fourth word follows the three light counts
        ogfx::InlineConstantsInfo push{};
        push.layout = geometry_node()->context().pipeline_layout;
        push.stages = ogfx::ShaderStageFlags::Fragment;
        push.offset = 128u + 3u * sizeof(uint32_t);
        push.size = sizeof(key);
        push.data = &key;
        cmd.set_inline_constants(push);
        draw_renderables(cmd, m_source);
    }

    const omega::PbrOpaqueRenderFeature& m_source;
    omega::ComponentSystem& m_components;
    SurfaceLightPicker m_picker;
    uint32_t m_mode = 0;
};

class SurfaceView final : public orenderer::IRenderFeature
{
  public:
    explicit SurfaceView(const SurfaceViewDesc& desc) : m_desc(desc), m_capture(desc) {}
    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    void select(uint32_t mode, bool enabled)
    {
        if (enabled || mode == m_mode)
        {
            m_mode = enabled ? mode : 0u;
            m_capture.set_mode(m_mode);
        }
    }

    void draw_settings()
    {
        if (m_mode >= 14)
            m_capture.draw_light_picker();
        if (hdr())
            ImGui::SliderFloat("Preview exposure", &m_ev, -14.f, 14.f, "%+.1f EV", ImGuiSliderFlags_AlwaysClamp);
    }

  private:
    bool hdr() const { return (m_mode >= 9 && m_mode <= 13) || m_mode == 15; }
    SurfaceViewDesc m_desc;
    SurfaceCapture m_capture;
    uint32_t m_mode = 0;
    float m_ev = 0.f;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
    orendergraph::ResourceWriteDesc image_descriptors() const;
    void execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context);
};

orendergraph::ResourceWriteDesc SurfaceView::image_descriptors() const
{
    orendergraph::ImageBinding color{};
    color.binding = 0;
    color.image_view = m_desc.color.view;
    color.image_state = ogfx::ImageState::Common;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;
    orendergraph::ImageBinding source{};
    source.binding = 1;
    source.image_view = m_capture.out_image_view();
    source.image_state = ogfx::ImageState::ShaderRead;
    write.write_info.textures = {color, source};
    return write;
}

void SurfaceView::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    m_capture.build(ctx);
    m_capture.geometry_node()->set_execution_condition([this] { return m_mode != 0u; });
    rg.add_explicit_dependency(m_desc.source.node(), m_capture.geometry_node());
    ogfx::DescriptorPoolDesc pool{};
    pool.max_sets = 1;
    pool.sizes = {{ogfx::ResourceType::StorageTexture, 1}, {ogfx::ResourceType::SampledTexture, 1}};
    rg.get_resource_allocator().create_pool(pool);

    m_node = rg.add_node<orendergraph::ComputeContext>(
        "PBR Surface Resolve",
        [this](orendergraph::RenderGraph& graph, orendergraph::ComputeContext::Desc& desc)
        {
            graph.read(m_capture.out_image(), ogfx::ImageState::ShaderRead);
            graph.write(m_desc.color.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;
            desc.compute_shader_desc.entry_point = "CSMain";
            desc.compute_shader_desc.bytecode =
                load_shader(std::filesystem::path("shaders") / ("debug/pbr_surface.comp." OGRAPHICS_SHADER_FORMAT));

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
            constants.size = sizeof(omega::Vector4);
            constants.stages = ogfx::ShaderStageFlags::Compute;
            desc.inline_constants_ranges.push_back(constants);

            const auto* image = graph.get_resource(m_desc.color.image);
            desc.group_count_x = (image->width() + workgroup_size - 1) / workgroup_size;
            desc.group_count_y = (image->height() + workgroup_size - 1) / workgroup_size;
            desc.group_count_z = 1;
        });

    m_node->set_execution_condition([this] { return m_mode != 0u; });
    m_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                               orendergraph::RenderGraphNode<orendergraph::ComputeContext>& node)
                        { execute(cmd, node.context()); });
}

void SurfaceView::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    m_capture.on_swapchain_recreated(ctx);
    auto& desc = m_node->descriptor();
    auto write = image_descriptors();
    desc.resource_writes_desc[0] = write;
    m_node->context().update_resource_set(rg, write);
    const auto* image = rg.get_resource(m_desc.color.image);
    desc.group_count_x = (image->width() + workgroup_size - 1) / workgroup_size;
    desc.group_count_y = (image->height() + workgroup_size - 1) / workgroup_size;
}

void SurfaceView::execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context)
{
    omega::Vector4 constants(std::exp2(m_ev), hdr() ? 1.f : 0.f, m_mode == 1 ? 1.f : 0.f, 0.f);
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

void register_surface_visualizations(orenderer::RenderPipeline& pipeline, DebugVisualizationRegistry& registry,
                                     const omega::RenderDebugResources&, const omega::ScenePipelineOutput& output,
                                     const omega::ScenePipelineDesc& scene, const std::function<omega::RenderView()>&,
                                     const std::function<omega::RenderViewPose()>&)
{

    const omega::PbrOpaqueRenderFeature* source = nullptr;
    for (const auto& f : pipeline.features())
        if ((source = dynamic_cast<const omega::PbrOpaqueRenderFeature*>(f.get())))
            break;
    if (!source)
        return;

    SurfaceViewDesc desc{output.color, *source, scene.components};
    auto& feature = pipeline.add_feature<SurfaceView>(desc, "PBR Surface Visualization");
    const auto add = [&](uint32_t mode, const char* id, const char* name, const char* category)
    {
        registry.register_visualization({id, name, category,
                                         [&feature, mode](bool enabled) { feature.select(mode, enabled); },
                                         [&feature]()
                                         {
                                             feature.draw_settings();
                                         }});
    };
    add(1, "pbr_surface.base_color", "Base Color", "Material");
    add(2, "pbr_surface.metalness", "Metalness", "Material");
    add(3, "pbr_surface.authored_roughness", "Authored Roughness", "Material");
    add(4, "pbr_surface.effective_roughness", "Effective Roughness", "Material");
    add(5, "pbr_surface.specular_aa_delta", "Specular AA Delta", "Material");
    add(6, "pbr_surface.world_normal", "World Normal", "Material");
    add(7, "pbr_surface.environment_fresnel", "Environment Fresnel", "BRDF");
    add(8, "pbr_surface.normal_map_variance", "Normal Map Variance", "Material");
    add(9, "pbr_surface.emissive", "Emissive", "Material");
    add(10, "pbr_surface.direct_diffuse", "Direct Diffuse", "Lighting");
    add(11, "pbr_surface.direct_specular", "Direct Specular", "Lighting");
    add(12, "pbr_surface.indirect_diffuse", "Indirect Diffuse", "Lighting");
    add(13, "pbr_surface.indirect_specular", "Indirect Specular", "Lighting");
    add(14, "pbr_surface.direct_fresnel", "Direct Fresnel", "BRDF");
    add(15, "pbr_surface.ggx_distribution", "GGX Distribution", "BRDF");
    add(16, "pbr_surface.smith_geometry", "Smith Geometry", "BRDF");
    add(17, "pbr_surface.shadow_visibility", "Shadow Visibility", "Lighting");
}

} // namespace omega_editor
