#include <omega_shadows/features/shadows/shadow_map_gen.hpp>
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

#include <omega_lights/lighting/point_light.hpp>
#include <omega_lights/lighting/spot_light.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>
#include <algorithm>
#include <string>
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
    uint32_t kind;
    uint32_t mode;
    uint32_t slice;
    float gain;
    uint32_t linear_depth;
    uint32_t page_count;
    uint32_t page = 0;
};
static_assert(sizeof(CascadeConstants) == 128);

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
            desc.resource_set_layouts_desc = {images, m_desc.resources.shadows->shadow_data_layout_desc(),
                                              m_desc.resources.shadows->atlas_layout_desc(),
                                              m_desc.resources.lights->resource_set_layout_desc()};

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
    m_node->set_execution_condition([this] { return m_mode != Mode::Off; });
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

void ShadowCascadeVisualization::select(Mode mode, bool enabled)
{
    if (enabled)
        m_mode = mode;
    else if (m_mode == mode)
        m_mode = Mode::Off;
}

template <class Visit> bool ShadowCascadeVisualization::visit_lights(const uint32_t* counts, Visit visit) const
{
    auto& components = m_desc.components;
    const auto each = [&]<class Light, class Shadow>(uint32_t kind)
    {
        if (!components.has_storage<Light>() || !components.has_storage<Shadow>())
            return false;
        const auto& storage = components.get_storage<Light>();
        const uint32_t count = counts ? std::min(counts[kind], storage.size()) : storage.size();
        for (uint32_t i = 0; i < count; ++i)
        {
            const auto entity = storage.entity_at(i);
            if (components.get<Shadow>(entity) && visit(Choice{entity, kind}, i))
                return true;
        }
        return false;
    };
    if (each.template operator()<omega::DirectionalLight, omega::DirectionalShadow>(0))
        return true;
    if (m_mode == Mode::Cascades)
        return false;
    if (each.template operator()<omega::PointLight, omega::PointShadow>(1))
        return true;
    return each.template operator()<omega::SpotLight, omega::SpotShadow>(2);
}

std::optional<ShadowCascadeVisualization::Choice> ShadowCascadeVisualization::resolve(const uint32_t* counts,
                                                                                      uint32_t& index)
{
    std::optional<Choice> first;
    index = INVALID_LIGHT_INDEX;
    const bool found = visit_lights(counts,
                                    [&](Choice item, uint32_t i)
                                    {
                                        if (!first)
                                        {
                                            first = item;
                                            index = i;
                                        }
                                        if (!m_light)
                                            return true;
                                        if (m_light->entity == item.entity && m_light->kind == item.kind)
                                        {
                                            first = item;
                                            index = i;
                                            return true;
                                        }
                                        return false;
                                    });
    if (!found && !counts)
        m_light.reset();
    return first;
}

void ShadowCascadeVisualization::execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context)
{
    const uint32_t frame = m_desc.graphics.current_frame();
    auto* shadows = m_desc.resources.shadows->shadow_data_set(frame);
    auto* atlas = m_desc.resources.shadows->atlas_set(frame);
    auto* lights = m_desc.resources.lights->resource_set(frame);
    if (!shadows || !atlas || !lights)
        return;

    const auto counts = m_desc.resources.lights->light_counts(frame);
    const auto pose = m_desc.pose();
    CascadeConstants constants{};
    constants.inverse_view_projection = omega::inverse(m_desc.view().view_projection);
    constants.camera_position = omega::Vector4(pose.position, 0.0f);
    constants.camera_forward = omega::Vector4(pose.forward, 0.0f);
    const uint32_t sizes[] = {counts.directional_light_count, counts.point_light_count, counts.spot_light_count};
    const bool whole = m_mode == Mode::Atlas && m_whole_page && m_desc.generator;
    constants.mode = whole ? 5u : static_cast<uint32_t>(m_mode);
    if (!whole)
    {
        const auto selection = resolve(sizes, constants.light_index);
        constants.kind = selection ? selection->kind : 0u;
    }
    constants.slice = static_cast<uint32_t>(m_slice);
    constants.gain = m_gain;
    constants.linear_depth = m_linear ? 1u : 0u;
    constants.page_count = m_desc.resources.shadows->max_atlas_descriptors();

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
    bind.set_index = 2;
    bind.resource_set = atlas;
    cmd.bind_resource_set(bind);
    bind.set_index = 3;
    bind.resource_set = lights;
    cmd.bind_resource_set(bind);

    const auto& desc = m_node->descriptor();
    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
    if (!whole)
        return;

    const auto& generator = *m_desc.generator;
    const auto pages = generator.atlas_pages();
    if (pages.empty())
        return;
    auto page = std::find_if(pages.begin(), pages.end(), [&](const auto& p) { return p.handle.index == m_page; });
    if (page == pages.end())
        page = pages.begin();
    if (!page->resolution || page->handle.index >= constants.page_count)
        return;

    // Finish clearing the canvas before dispatching disjoint live tile rectangles
    ogfx::MemoryBarrierInfo barrier{};
    barrier.src_stages = barrier.dst_stages = ogfx::PipelineStage::ComputeShader;
    barrier.src_access = barrier.dst_access = ogfx::AccessFlags::ShaderWrite;
    cmd.memory_barrier(barrier);
    constants.mode = 6u;
    constants.page = page->handle.index;
    const auto side = std::min(desc.group_count_x, desc.group_count_y) * workgroup_size;
    visit_lights(sizes,
                 [&](Choice item, uint32_t index)
                 {
                     constexpr omega::ShadowMapType types[] = {omega::ShadowMapType::Directional,
                                                               omega::ShadowMapType::Point, omega::ShadowMapType::Spot};
                     const auto type = types[item.kind];
                     const auto count = generator.view_count(type, item.entity);
                     for (uint32_t i = 0; i < count; ++i)
                     {
                         const auto view = generator.shadow_view(type, item.entity, i);
                         if (!view || view->placement.handle.page != page->handle)
                             continue;
                         constants.light_index = index;
                         constants.kind = item.kind;
                         constants.slice = i;
                         const auto pixels =
                             (uint64_t(side) * view->placement.tile.size + page->resolution - 1u) / page->resolution;
                         const auto groups = static_cast<uint32_t>((pixels + workgroup_size - 1u) / workgroup_size);
                         if (groups)
                         {
                             cmd.set_inline_constants(push);
                             cmd.dispatch({groups, groups, 1});
                         }
                     }
                     return false;
                 });
}

void ShadowCascadeVisualization::depth_controls()
{
    ImGui::Checkbox("Linear depth", &m_linear);
    ImGui::SliderFloat("Contrast", &m_gain, 1.f, 4096.f, "%.1f",
                       ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
    ImGui::TextDisabled("Near is bright. Far and clear depth are black.");
}

void ShadowCascadeVisualization::draw_settings()
{
    if (m_mode == Mode::Atlas && m_desc.generator)
    {
        ImGui::Checkbox("Whole atlas page", &m_whole_page);
        if (m_whole_page)
        {
            const auto pages = m_desc.generator->atlas_pages();
            if (pages.empty())
            {
                ImGui::TextDisabled("No allocated atlas pages.");
                return;
            }
            const auto selected =
                std::find_if(pages.begin(), pages.end(), [&](const auto& p) { return p.handle.index == m_page; });
            if (selected == pages.end())
                m_page = pages.front().handle.index;
            const auto preview = "Page " + std::to_string(m_page);
            ImGui::SetNextItemWidth(200.0f);
            if (ImGui::BeginCombo("Atlas page", preview.c_str()))
            {
                for (const auto& p : pages)
                {
                    const auto name =
                        "Page " + std::to_string(p.handle.index) + " (" + std::to_string(p.resolution) + " px)";
                    const bool active = m_page == p.handle.index;
                    if (ImGui::Selectable(name.c_str(), active))
                        m_page = p.handle.index;
                    if (active)
                        ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            depth_controls();
            ImGui::TextWrapped("Tile borders: blue directional, amber point, green spot.");
            return;
        }
    }
    auto& components = m_desc.components;
    const auto label = [&](Choice item)
    {
        constexpr const char* types[] = {"Directional", "Point", "Spot"};
        return std::string(omega::entity_display_name(item.entity, components)) + " (" + types[item.kind] + ")";
    };
    uint32_t index;
    auto current = resolve(nullptr, index);
    const std::string preview = m_light ? label(*m_light) : "Automatic";
    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::BeginCombo("Light##CascadeDebugLight", preview.c_str()))
    {
        if (ImGui::Selectable("Automatic", !m_light))
        {
            m_light.reset();
            m_slice = 0;
        }
        visit_lights(nullptr,
                     [&](Choice item, uint32_t i)
                     {
                         ImGui::PushID(static_cast<int>(item.kind));
                         ImGui::PushID(static_cast<int>(i));
                         if (ImGui::Selectable(label(item).c_str(),
                                               m_light && m_light->kind == item.kind && m_light->entity == item.entity))
                         {
                             m_light = item;
                             m_slice = 0;
                         }
                         ImGui::PopID();
                         ImGui::PopID();
                         return false;
                     });
        ImGui::EndCombo();
        current = resolve(nullptr, index);
    }
    if (!current)
    {
        ImGui::TextDisabled("No matching shadow component in this scene.");
        return;
    }
    if (!m_light)
        ImGui::TextDisabled("%s", label(*current).c_str());
    if (m_mode == Mode::Depth || m_mode == Mode::Atlas)
    {
        if (current->kind == 0)
        {
            const auto* shadow = components.get<omega::DirectionalShadow>(current->entity);
            const int last = static_cast<int>(std::max(1u, shadow->cascades.count) - 1u);
            m_slice = std::clamp(m_slice, 0, last);
            if (last)
                ImGui::SliderInt("Cascade", &m_slice, 0, last, "%d", ImGuiSliderFlags_AlwaysClamp);
        }
        else if (current->kind == 1)
        {
            constexpr const char* faces[] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z"};
            m_slice = std::clamp(m_slice, 0, 5);
            ImGui::Combo("Face", &m_slice, faces, 6);
        }
        else
            m_slice = 0;
        depth_controls();
        if (m_mode == Mode::Atlas)
            ImGui::TextWrapped("Shows this light on the selected view's atlas page. Gold marks the selected tile.");
    }
    else if (m_mode == Mode::Cascades)
        ImGui::TextDisabled("Mixed colors mark cascade transitions.");
    else if (m_mode == Mode::UV)
        ImGui::TextDisabled("Red is U, green is V within the primary tile.");
    ImGui::TextDisabled("Gray indicates missing or out-of-coverage data.");
}

} // namespace omega_editor
