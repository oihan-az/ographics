#include <omega_pbr_editor/scene_template/templates/pbr_scene_setup.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline.hpp>

#include <omega_scene/prefab/prefab_system.hpp>
#include <omega/project/assets/project_asset_system.hpp>
#include <omega/core/loading/loading_sequence.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_graphics/camera/camera.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>

#include <glm/gtc/quaternion.hpp>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace omega_editor::pbr
{

std::filesystem::path model_path(const std::filesystem::path& directory, const char* source_path)
{
    return directory / "models" / "showcase" / source_path;
}

void validate_package(const std::filesystem::path& directory, const char* source_path, const char* name)
{
    const auto path = model_path(directory, source_path);
    const auto error = "Run omega_pbr_templates.py to install or verify " + std::string(name) + ". ";
    const std::filesystem::path source(source_path);
    const auto root = directory / "models" / "showcase" / *source.begin();
    std::ifstream input(root / "inventory.json", std::ios::binary);
    if (!input || !std::filesystem::is_regular_file(path) ||
        !std::filesystem::is_regular_file(root / "ATTRIBUTION.txt"))
        throw std::runtime_error(error + "Missing source or inventory for " + path.string());

    const auto inventory = nlohmann::json::parse(input);
    for (const auto& [relative, size] : inventory.at("sizes").items())
    {
        const auto file = root / relative;
        if (!std::filesystem::is_regular_file(file) || std::filesystem::file_size(file) != size.get<uint64_t>())
            throw std::runtime_error(error + "Missing or incomplete " + file.string());
    }
}

omega::Quaternion aim(omega::Vector3 direction)
{
    direction = glm::normalize(direction);
    const omega::Vector3 up = std::abs(direction.y) > 0.999f ? omega::Vector3{0, 0, -1} : omega::Vector3{0, 1, 0};
    return glm::normalize(glm::quatLookAtRH(direction, up));
}

omega::Entity place(SceneTemplateContext context, const char* name, omega::Vector3 position,
                    omega::Quaternion rotation = {1, 0, 0, 0})
{
    const auto entity = context.entities.create_entity();
    omega::set_entity_name(entity, context.components, name);
    omega::Transform transform;
    transform.position = position;
    transform.rotation = rotation;
    context.components.add(entity, transform);
    return entity;
}

void add_view(SceneTemplateContext context, const CameraShot& shot, float far_plane)
{
    const auto entity = place(context, shot.name, shot.eye, aim(shot.target - shot.eye));
    omega::PerspectiveCamera camera;
    camera.proj.field_of_view = omega::radians(shot.vertical_fov);
    camera.proj.near_plane = 0.08f;
    camera.proj.far_plane = far_plane;
    context.components.add(entity, camera);
}

void add_sun(SceneTemplateContext context, const PbrSceneSettings& p)
{
    const auto sun = place(context, "Sun", {0, 12, 0}, aim(p.sun_direction));
    omega::DirectionalLight light;
    light.color = p.sun_color;
    light.intensity = p.sun_intensity;
    context.components.add(sun, light);

    omega::DirectionalShadow shadow;
    shadow.map.resolution = 2048;
    shadow.cascades.count = 4;
    shadow.cascades.resolution_scale = 1.0f;
    shadow.cascades.split_mode = omega::CascadeSplitMode::Manual;
    shadow.cascades.manual_splits = {p.cascade_splits.x, p.cascade_splits.y, p.cascade_splits.z};
    shadow.cascades.blend_fraction = 0.20f;
    shadow.cascades.max_shadow_distance = p.shadow_distance;
    shadow.cascades.max_occluder_distance = p.caster_distance;
    shadow.compare.normal_bias = p.shadow_distance > 80.f ? 0.045f : 0.030f;
    shadow.compare.depth_bias = 0.00004f;
    shadow.filter.radius = 1.35f;
    context.components.add(sun, shadow);
}

void add_lamp(SceneTemplateContext context, const FixtureLight& lamp)
{
    if (lamp.target)
    {
        const auto entity = place(context, lamp.name, lamp.position, aim(*lamp.target - lamp.position));
        omega::SpotLight light;
        light.color = lamp.color;
        light.intensity = lamp.intensity;
        light.range = lamp.range;
        light.inner_angle = omega::radians(lamp.inner);
        light.outer_angle = omega::radians(lamp.outer);
        context.components.add(entity, light);
        omega::SpotShadow shadow;
        shadow.map.resolution = 1024;
        shadow.near_plane = lamp.shadow_near_plane;
        shadow.compare.normal_bias = 0.015f;
        shadow.filter.radius = 10.0f;
        context.components.add(entity, shadow);
    }
    else
    {
        const auto entity = place(context, lamp.name, lamp.position);
        omega::PointLight light;
        light.color = lamp.color;
        light.intensity = lamp.intensity;
        light.range = lamp.range;
        context.components.add(entity, light);
        omega::PointShadow shadow;
        shadow.map.resolution = 512;
        shadow.near_plane = lamp.shadow_near_plane;
        shadow.compare.normal_bias = 0.016f;
        shadow.filter.radius = 10.0f;
        context.components.add(entity, shadow);
    }
}

SceneTemplateDesc describe_scene(const PbrSceneSettings& p, const omega::ProjectRuntimeConfig& defaults)
{
    omega::PbrPipelineConfiguration settings;
    settings.ibl.diffuse_intensity = p.diffuse_ibl;
    settings.ibl.specular_intensity = p.specular_ibl;
    settings.auto_exposure.low_percentile = 0.27f;
    settings.auto_exposure.high_percentile = 0.94f;
    settings.auto_exposure.highlight_weight = 0.74f;
    settings.auto_exposure.min_exposure = p.min_exposure;
    settings.auto_exposure.max_exposure = p.max_exposure;
    settings.auto_exposure.speed_up = 1.8f;
    settings.auto_exposure.speed_down = 0.85f;
    settings.tone_mapping.compensation_ev = p.compensation_ev;
    settings.fog.grid.max_distance = p.shadow_distance;
    settings.fog.medium.extinction = p.extinction;
    settings.fog.medium.anisotropy = p.anisotropy;
    settings.fog.medium.height_falloff = 0.045f;
    settings.atmosphere.mie_anisotropy = 0.86f;
    settings.surface.specular_aa = true;
    settings.surface.allow_double_sided = true;
    settings.dithering.enabled = true;
    // Four 2048 cascades fill one 4096 page. Budget remaining pages for local shadow faces
    settings.shadow_page_budget = p.shadow_pages;
    settings.shadow_atlas.resolution = 4096;
    settings.shadow_lod.min_resolution = 256;
    settings.shadow_lod.culling_enabled = false;
    return {.key = p.key,
            .name = p.name,
            .description = p.description,
            .icon = SceneTemplateIcon::Model,
            .default_runtime = defaults,
            .initial_configurations = {{std::string(omega::PBR_SCENE_PIPELINE_ID),
                                        omega::encode_pbr_pipeline_configuration(settings)}},
            .opening_camera = p.opening.name,
            .initial_budget = nlohmann::json{{"cpu_bytes", p.cpu_mib << 20},
                                             {"gpu_bytes", p.gpu_mib << 20},
                                             {"cpu_streaming_bytes", 256ull << 20},
                                             {"upload_chunk_bytes", 8ull << 20},
                                             {"upload_bytes_per_update", 64ull << 20}}};
}

void copy_credits(SceneTemplateContext context, const char* source_path)
{
    // Keep source credits alongside the processed project, even after it leaves the checkout
    if (!context.project_directory.empty())
    {
        const std::filesystem::path source(source_path);
        const auto root = context.asset_directory / "models" / "showcase" / *source.begin();
        const auto notices = context.project_directory / "ThirdParty" / *source.begin();
        std::filesystem::create_directories(notices);
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root))
        {
            const auto& file = entry.path();
            if (!entry.is_regular_file() || (file.extension() != ".txt" && file.extension() != ".md"))
                continue;
            std::filesystem::copy_file(file, notices / file.filename(), std::filesystem::copy_options::skip_existing);
        }
    }
}

} // namespace omega_editor::pbr
