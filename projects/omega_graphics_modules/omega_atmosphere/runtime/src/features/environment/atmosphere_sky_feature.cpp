#include <omega_atmosphere/features/environment/atmosphere_sky_feature.hpp>

#include <omega_atmosphere/features/environment/environment_map_gen.hpp>
#include <omega_atmosphere/resources/gpu_atmosphere_view.hpp>
#include <omega/core/math/matrix_projection.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_graphics/camera/camera_system.hpp>
#include <omega_graphics/loader/loader.hpp>

#include <ogfx/resource_allocator.hpp>
#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <filesystem>

namespace omega
{
namespace
{

constexpr uint32_t workgroup_size = 8;

void describe_targets(orendergraph::RenderGraph& graph, const AtmosphereSkyFeatureDesc& sky,
                      orendergraph::ComputeContext::Desc& desc)
{
    const auto* image = graph.get_resource(sky.color.image);
    desc.group_count_x = (image->width() + workgroup_size - 1) / workgroup_size;
    desc.group_count_y = (image->height() + workgroup_size - 1) / workgroup_size;
    desc.group_count_z = 1;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;
    write.write_info.textures = {{0, 0, sky.depth.view, ogfx::ImageState::ShaderRead},
                                 {1, 0, sky.color.view, ogfx::ImageState::Common}};
    desc.resource_writes_desc = {write};
}

Matrix4 sky_view_projection(const AtmosphereSkyFeatureDesc& sky, uint32_t width, uint32_t height)
{
    auto camera = sky.cameras.get_camera_data(sky.atmosphere.camera(), sky.camera_type);
    // Keep the ray basis independent of world translation. The observer position is supplied separately
    camera.view[3] = Vector4(0.0f, 0.0f, 0.0f, 1.0f);

    // Preserve the perspective background used by orthographic editor views
    if (sky.camera_type == CameraType::Orthographic)
    {
        PerspectiveProjection projection{};
        projection.field_of_view = radians(90.0f);
        projection.aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
        camera.projection = perspective_projection(projection);
    }
    return camera.projection * camera.view;
}

} // namespace

void AtmosphereSkyFeature::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();
    ogfx::DescriptorPoolDesc pool{};
    pool.max_sets = 1;
    pool.sizes = {{ogfx::ResourceType::SampledTexture, 1}, {ogfx::ResourceType::StorageTexture, 1}};
    rg.get_resource_allocator().create_pool(pool);

    m_node = rg.add_node<orendergraph::ComputeContext>(
        "Atmosphere Sky",
        [this](orendergraph::RenderGraph& graph, orendergraph::ComputeContext::Desc& desc)
        {
            graph.read(m_desc.depth.image, ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Depth});
            graph.write(m_desc.color.image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            const std::filesystem::path dir = "shaders/environment_map";
            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;
            desc.compute_shader_desc.entry_point = "CSMain";
            desc.compute_shader_desc.bytecode = load_shader(dir / ("atmosphere_sky.comp." OGRAPHICS_SHADER_FORMAT));

            ogfx::InlineConstantRange constants{};
            constants.stages = ogfx::ShaderStageFlags::Compute;
            constants.size = sizeof(GpuAtmosphereView);
            desc.inline_constants_ranges = {constants};

            ogfx::ResourceSetLayoutDesc layout{};
            layout.bindings = {{0, ogfx::ResourceType::SampledTexture, 1, ogfx::ShaderStageFlags::Compute},
                               {1, ogfx::ResourceType::StorageTexture, 1, ogfx::ShaderStageFlags::Compute}};
            desc.resource_set_layouts_desc = {layout};
            desc.resource_sets_desc = {orendergraph::ResourceSetDesc{}};
            describe_targets(graph, m_desc, desc);
        });

    m_node->set_execute(
        [this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::ComputeContext>& node)
        {
            const auto& sky = m_desc.atmosphere;
            const Entity light = sky.settings().enabled ? sky.sun() : Entity{};
            const auto* sun = light.is_valid() ? sky.components().get<DirectionalLight>(light) : nullptr;
            if (!sun)
                return; // Keep the opaque pass clear color

            const auto* image = graph.get_resource(m_desc.color.image);
            const auto data = gpu_atmosphere_data(sky.settings(), *sun, light, sky.camera(), m_desc.transforms);
            const auto projection = sky_view_projection(m_desc, image->width(), image->height());
            const auto view = gpu_atmosphere_view(data, projection);

            ogfx::ResourceSetBindInfo bind{};
            bind.layout = node.context().pipeline_layout;
            bind.pipeline_type = ogfx::PipelineType::Compute;
            bind.set_index = 0;
            bind.resource_set = node.context().resource_sets[0];
            cmd.bind_resource_set(bind);

            ogfx::InlineConstantsInfo push{};
            push.layout = node.context().pipeline_layout;
            push.stages = ogfx::ShaderStageFlags::Compute;
            push.size = sizeof(view);
            push.data = &view;
            cmd.set_inline_constants(push);

            const auto& desc = node.descriptor();
            cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
        });
}

void AtmosphereSkyFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    auto& graph = ctx.render_graph();
    auto& desc = m_node->descriptor();
    describe_targets(graph, m_desc, desc);
    m_node->context().update_resource_set(graph, desc.resource_writes_desc[0]);
}

} // namespace omega
