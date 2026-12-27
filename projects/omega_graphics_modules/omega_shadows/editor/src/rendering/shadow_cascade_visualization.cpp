#include <omega_shadows_editor/rendering/shadow_cascade_visualization.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_lights/resources/light_data_provider.hpp>
#include <omega_shadows/resources/shadow_data_provider.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_graphics/loader/loader.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/resource_allocator.hpp>

#include <imgui.h>

#include <filesystem>
#include <limits>

namespace omega_editor
{

namespace
{

constexpr uint32_t workgroup_size = 8;
constexpr uint32_t INVALID_LIGHT_INDEX = std::numeric_limits<uint32_t>::max();

struct CascadeConstants
{
    omega::Matrix4 inverse_view_projection;
    omega::Vector4 camera_position;
    omega::Vector4 camera_forward;
    uint32_t light_index;
    uint32_t padding1 = 0;
    uint32_t padding2 = 0;
    uint32_t padding3 = 0;
};
static_assert(sizeof(CascadeConstants) == 112);

} // namespace

ShadowCascadeVisualization::ShadowCascadeVisualization(const ShadowCascadeVisualizationDesc& desc) : m_desc(desc) {}

orendergraph::ResourceWriteDesc ShadowCascadeVisualization::image_descriptors() const
{
    orendergraph::ImageBinding depth{};
    depth.binding = 0;
    depth.image_view = m_desc.depth.view;
    depth.image_state = ogfx::ImageState::ShaderRead;

    orendergraph::ImageBinding color{};
    color.binding = 1;
    color.image_view = m_desc.color.view;
    color.image_state = ogfx::ImageState::Common;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;
    write.write_info.textures = {depth, color};
    return write;
}

void ShadowCascadeVisualization::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    ogfx::DescriptorPoolDesc pool{};
    pool.max_sets = 1;
    pool.sizes = {{ogfx::ResourceType::SampledTexture, 1}, {ogfx::ResourceType::StorageTexture, 1}};
    rg.get_resource_allocator().create_pool(pool);

    m_node = rg.add_node<orendergraph::ComputeContext>(
        "Shadow Cascade Visualization",
        [this](orendergraph::RenderGraph& graph, orendergraph::ComputeContext::Desc& desc)
        {
            graph.read(m_desc.depth.image, ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Depth});
            graph.write(m_desc.color.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;
            desc.compute_shader_desc.entry_point = "CSMain";
            desc.compute_shader_desc.bytecode =
                load_shader(std::filesystem::path("shaders") / ("debug/shadow_cascades.comp." OGRAPHICS_SHADER_FORMAT));

            ogfx::ResourceSetLayoutDesc images{};
            images.bindings = {{0, ogfx::ResourceType::SampledTexture, 1, ogfx::ShaderStageFlags::Compute},
                               {1, ogfx::ResourceType::StorageTexture, 1, ogfx::ShaderStageFlags::Compute}};
            desc.resource_set_layouts_desc = {images, m_desc.resources.shadows->shadow_data_layout_desc()};

            orendergraph::ResourceSetDesc set{};
            set.resource_set_layout_idx = 0;
            desc.resource_sets_desc.push_back(set);
            desc.resource_writes_desc.push_back(image_descriptors());

            ogfx::InlineConstantRange constants{};
            constants.offset = 0;
            constants.size = sizeof(CascadeConstants);
            constants.stages = ogfx::ShaderStageFlags::Compute;
            desc.inline_constants_ranges.push_back(constants);

            const auto* image = graph.get_resource(m_desc.color.image);
            desc.group_count_x = (image->width() + workgroup_size - 1) / workgroup_size;
            desc.group_count_y = (image->height() + workgroup_size - 1) / workgroup_size;
            desc.group_count_z = 1;
        });

    // Descriptor sets are updated by their producer nodes before use
    rg.add_explicit_dependency(m_desc.resources.shadow_node, m_node);
    rg.add_explicit_dependency(m_desc.resources.light_node, m_node);
    m_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                               orendergraph::RenderGraphNode<orendergraph::ComputeContext>& node)
                        { execute(cmd, node.context()); });
}

void ShadowCascadeVisualization::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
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

uint32_t ShadowCascadeVisualization::light_index(uint32_t count) const
{
    auto& components = m_desc.components;
    if (!count || !components.has_storage<omega::DirectionalLight>())
        return INVALID_LIGHT_INDEX;

    const auto& storage = components.get_storage<omega::DirectionalLight>();
    if (m_light && storage.contains(*m_light) && components.get<omega::DirectionalShadow>(*m_light))
    {
        const auto index = storage.get_index(*m_light);
        if (index < count)
            return index;
    }

    for (uint32_t i = 0; i < count && i < storage.size(); ++i)
        if (components.get<omega::DirectionalShadow>(storage.entity_at(i)))
            return i;
    return INVALID_LIGHT_INDEX;
}

void ShadowCascadeVisualization::execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context)
{
    if (!m_enabled)
        return;

    const uint32_t frame = m_desc.graphics.current_frame();
    auto* shadows = m_desc.resources.shadows->shadow_data_set(frame);
    if (!shadows)
        return;

    const auto counts = m_desc.resources.lights->light_counts(frame);
    const auto pose = m_desc.pose();
    CascadeConstants constants{};
    constants.inverse_view_projection = omega::inverse(m_desc.view().view_projection);
    constants.camera_position = omega::Vector4(pose.position, 0.0f);
    constants.camera_forward = omega::Vector4(pose.forward, 0.0f);
    constants.light_index = light_index(counts.directional_light_count);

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
    bind.set_index = 1;
    bind.resource_set = shadows;
    cmd.bind_resource_set(bind);

    const auto& desc = m_node->descriptor();
    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
}

void ShadowCascadeVisualization::draw_settings()
{
    auto& components = m_desc.components;
    if (m_light &&
        (!components.get<omega::DirectionalLight>(*m_light) || !components.get<omega::DirectionalShadow>(*m_light)))
        m_light.reset();

    const std::string label = m_light ? omega::entity_display_name(*m_light, components) : "Automatic";
    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::BeginCombo("Light##CascadeDebugLight", label.c_str()))
    {
        if (ImGui::Selectable("Automatic", !m_light))
            m_light.reset();
        for (const auto entity : components.entities_with<omega::DirectionalLight>())
        {
            if (!components.get<omega::DirectionalShadow>(entity))
                continue;
            const std::string name = omega::entity_display_name(entity, components);
            const auto index = components.get_storage<omega::DirectionalLight>().get_index(entity);
            ImGui::PushID(static_cast<int>(index));
            if (ImGui::Selectable(name.c_str(), m_light && *m_light == entity))
                m_light = entity;
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    ImGui::TextDisabled("Gray: outside cascade coverage");
    ImGui::TextDisabled("Blended colors: cascade transitions");
}

} // namespace omega_editor
