#include <omega_atmosphere/features/environment/environment_map_gen.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/commands/barrier_commands.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/loader/loader.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_lights/resources/gpu_light_data.hpp>
#include <omega_atmosphere/features/environment/atmosphere_selection.hpp>
#include <omega_atmosphere/resources/gpu_atmosphere_data.hpp>

#include <filesystem>
#include <tuple>
#include <vector>
#include <bit>
#include <stdexcept>
#include <utility>

namespace omega
{

namespace
{

constexpr uint32_t workgroup_size = 8;
// Six faces share the same per-face resolution
constexpr uint32_t cubemap_face_count = 6;

} // namespace

EnvironmentMapGen::EnvironmentMapGen(const EnvironmentMapGenDesc& desc) : m_desc(desc) {}

void EnvironmentMapGen::build(orenderer::RenderFeatureContext& ctx)
{
    m_rebuild_requested = false;
    build_cubemap(ctx, m_desc.atmosphere.cubemap_resolution);
    m_environment_node->set_execution_key(
        [this](orendergraph::RenderGraph&)
        {
            const auto& sky = m_desc.atmosphere;
            const Entity light = sky.enabled ? sun() : Entity{};
            const auto* source = light.is_valid() ? m_desc.components.get<DirectionalLight>(light) : nullptr;
            const auto data =
                source ? gpu_component_data(*source, light, m_desc.transforms) : GpuComponentData<DirectionalLight>{};

            // A missing sun produces the same black cube regardless of scattering settings
            static const AtmosphereSettings inactive{};
            const auto& medium = source ? sky : inactive;
            return std::tuple{light,
                              data.direction,
                              data.color_intensity,
                              medium.planet_radius,
                              medium.atmosphere_radius,
                              medium.ground_offset,
                              medium.rayleigh_scale_height,
                              medium.mie_scale_height,
                              medium.rayleigh_scattering,
                              medium.mie_scattering,
                              medium.mie_anisotropy,
                              medium.view_samples,
                              medium.sun_samples};
        });
}

void AtmosphereCubemap::build_cubemap(orenderer::RenderFeatureContext& ctx, int resolution)
{
    if (!AtmosphereSettings::valid_resolution(resolution))
        throw std::invalid_argument("Invalid atmosphere cubemap resolution");
    m_active_resolution = resolution;
    create_resources(ctx.render_graph());
    add_node(ctx.render_graph());
}

std::optional<GpuAtmosphereData> EnvironmentMapGen::atmosphere_data() const
{
    const auto& atmosphere = m_desc.atmosphere;
    const Entity light = atmosphere.enabled ? sun() : Entity{};
    const auto* source = light.is_valid() ? m_desc.components.get<DirectionalLight>(light) : nullptr;
    if (!source)
        return std::nullopt;

    // Bake at the world origin plus ground offset, independent of the current camera
    return gpu_atmosphere_data(atmosphere, *source, light, Vector3(0.0f), m_desc.transforms);
}

void EnvironmentMapGen::set_settings(const AtmosphereSettings& settings)
{
    if (!AtmosphereSettings::valid_resolution(settings.cubemap_resolution))
        throw std::invalid_argument("Invalid atmosphere cubemap resolution");
    m_desc.atmosphere = settings;
    m_rebuild_requested = active_resolution() != 0 && settings.cubemap_resolution != active_resolution();
}

bool EnvironmentMapGen::take_pipeline_rebuild_request()
{
    return std::exchange(m_rebuild_requested, false);
}

Entity EnvironmentMapGen::sun() const
{
    return resolve_atmosphere_sun(m_desc.entities, m_desc.components, m_desc.scene, m_desc.atmosphere.sun_id);
}

void AtmosphereCubemap::create_resources(orendergraph::RenderGraph& rg)
{
    const auto environment_resolution = static_cast<uint32_t>(m_active_resolution);
    ogfx::ImageDesc image_desc{};
    image_desc.width = environment_resolution;
    image_desc.height = environment_resolution;
    image_desc.format = ogfx::Format::RGBA16_FLOAT;
    image_desc.usage = ogfx::ImageUsage::Storage | ogfx::ImageUsage::Sampled | ogfx::ImageUsage::TransferSrc |
                       ogfx::ImageUsage::TransferDst;
    image_desc.mip_levels = std::bit_width(environment_resolution);
    image_desc.array_layers = cubemap_face_count;
    image_desc.type = ogfx::ImageType::Cube;
    m_environment_map = rg.create_resource<ogfx::Image>(image_desc);

    // Storage view: compute writes to six 2D array layers
    ogfx::ImageViewDesc storage_view_desc{};
    storage_view_desc.image = rg.get_resource(m_environment_map);
    storage_view_desc.type = ogfx::ImageViewType::View2DArray;
    storage_view_desc.aspect = ogfx::ImageAspect::Color;
    storage_view_desc.base_array_layer = 0;
    storage_view_desc.array_layer_count = cubemap_face_count;
    storage_view_desc.base_mip_level = 0;
    storage_view_desc.mip_level_count = 1;
    m_environment_map_storage_view = rg.create_resource<ogfx::ImageView>(storage_view_desc);

    // Cube view: other shaders sample the environment by direction
    ogfx::ImageViewDesc cube_view_desc{};
    cube_view_desc.image = rg.get_resource(m_environment_map);
    cube_view_desc.type = ogfx::ImageViewType::Cube;
    cube_view_desc.aspect = ogfx::ImageAspect::Color;
    cube_view_desc.base_array_layer = 0;
    cube_view_desc.array_layer_count = cubemap_face_count;
    cube_view_desc.base_mip_level = 0;
    cube_view_desc.mip_level_count = image_desc.mip_levels;
    m_environment_map_view = rg.create_resource<ogfx::ImageView>(cube_view_desc);
}

void AtmosphereCubemap::add_node(orendergraph::RenderGraph& rg)
{
    m_environment_node = rg.add_node<orendergraph::ComputeContext>(
        "Environment Map Generation",
        [this](orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc)
        {
            rg.write(m_environment_map, ogfx::ImageState::Common, {}, ogfx::ImageState::ShaderRead, true);

            const std::filesystem::path shader_path =
                std::filesystem::path("shaders/") /
                ("environment_map/environment_map_gen.comp." OGRAPHICS_SHADER_FORMAT);

            ogfx::ShaderDesc shader_desc{};
            shader_desc.stage = ogfx::ShaderStage::Compute;
            shader_desc.entry_point = "CSMain";
            shader_desc.bytecode = load_shader(shader_path);

            desc.compute_shader_desc = shader_desc;

            // Set 0, binding 0
            ogfx::ResourceBindingDesc image_binding{};
            image_binding.binding = 0;
            image_binding.type = ogfx::ResourceType::StorageTexture;
            image_binding.array_count = 1;
            image_binding.stages = ogfx::ShaderStageFlags::Compute;

            ogfx::ResourceSetLayoutDesc set_layout_desc{};
            set_layout_desc.bindings = {image_binding};

            desc.resource_set_layouts_desc.push_back(set_layout_desc);

            // Push constants
            ogfx::InlineConstantRange constants_range{};
            constants_range.stages = ogfx::ShaderStageFlags::Compute;
            constants_range.offset = 0;
            constants_range.size = sizeof(GpuAtmosphereData);

            desc.inline_constants_ranges.push_back(constants_range);

            // Resource set
            orendergraph::ResourceSetDesc resource_set_desc{};
            resource_set_desc.resource_set_layout_idx = 0;

            desc.resource_sets_desc.push_back(resource_set_desc);

            // Storage image descriptor write
            orendergraph::ImageBinding storage_binding{};
            storage_binding.binding = 0;
            storage_binding.image_view = m_environment_map_storage_view;
            storage_binding.image_state = ogfx::ImageState::Common;

            orendergraph::ResourceWriteDesc write_desc{};
            write_desc.resource_set_idx = 0;
            write_desc.write_info.textures = {storage_binding};

            desc.resource_writes_desc.push_back(write_desc);

            const auto environment_resolution = static_cast<uint32_t>(m_active_resolution);
            desc.group_count_x = (environment_resolution + workgroup_size - 1) / workgroup_size;
            desc.group_count_y = (environment_resolution + workgroup_size - 1) / workgroup_size;
            desc.group_count_z = cubemap_face_count;
        });

    m_environment_node->set_execution_frequency(orendergraph::ExecutionFrequency::Once);

    m_environment_node->set_execute(
        [this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::ComputeContext>& node)
        {
            orendergraph::ComputeContext& ctx = node.context();
            const auto& desc = node.descriptor();

            // Bind storage image
            ogfx::ResourceSetBindInfo bind_info{};
            bind_info.layout = ctx.pipeline_layout;
            bind_info.resource_set = ctx.resource_sets[0];
            bind_info.set_index = 0;
            bind_info.pipeline_type = ogfx::PipelineType::Compute;

            cmd.bind_resource_set(bind_info);

            if (const auto constants = atmosphere_data())
            {
                ogfx::InlineConstantsInfo constants_info{};
                constants_info.layout = ctx.pipeline_layout;
                constants_info.stages = ogfx::ShaderStageFlags::Compute;
                constants_info.offset = 0;
                constants_info.size = sizeof(GpuAtmosphereData);
                constants_info.data = &*constants;

                cmd.set_inline_constants(constants_info);

                cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});

                // Generate mipmaps
                {
                    ogfx::Image* image = rg.get_resource(m_environment_map);

                    ogfx::ImageTransitionInfo source_transition{};
                    source_transition.image = image;
                    source_transition.old_state = ogfx::ImageState::Common;
                    source_transition.new_state = ogfx::ImageState::TransferDst;
                    source_transition.base_mip_level = 0;
                    source_transition.mip_level_count = image->mip_levels();
                    source_transition.base_array_layer = 0;
                    source_transition.array_layer_count = image->array_layers();
                    cmd.transition_image(source_transition);

                    ogfx::GenerateMipmapsInfo mipmap_info{};
                    mipmap_info.image = rg.get_resource(m_environment_map);
                    cmd.generate_mipmaps(mipmap_info);
                }
            }
            else
            {
                ogfx::Image* image = rg.get_resource(m_environment_map);

                ogfx::ImageTransitionInfo source_transition{};
                source_transition.image = image;
                source_transition.old_state = ogfx::ImageState::Common;
                source_transition.new_state = ogfx::ImageState::TransferDst;
                source_transition.base_mip_level = 0;
                source_transition.mip_level_count = image->mip_levels();
                source_transition.base_array_layer = 0;
                source_transition.array_layer_count = image->array_layers();
                cmd.transition_image(source_transition);

                ogfx::ImageClearInfo clear{};
                clear.image = image;
                clear.mip_level_count = image->mip_levels();
                clear.array_layer_count = image->array_layers();
                cmd.clear_image(clear);

                source_transition.old_state = ogfx::ImageState::TransferDst;
                source_transition.new_state = ogfx::ImageState::ShaderRead;
                cmd.transition_image(source_transition);
            }
        });
}

} // namespace omega
