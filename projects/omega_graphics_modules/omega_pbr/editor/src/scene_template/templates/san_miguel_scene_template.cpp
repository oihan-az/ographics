#include <omega_pbr_editor/scene_template/templates/san_miguel_scene_template.hpp>
#include <omega_pbr_editor/scene_template/templates/pbr_scene_setup.hpp>
#include <omega_scene/prefab/prefab_system.hpp>
#include <omega/project/assets/project_asset_system.hpp>
#include <omega/core/loading/loading_sequence.hpp>
#include <omega_importing/assimp/assimp_import_settings.hpp>

#include <stdexcept>
#include <utility>

namespace omega_editor
{
namespace
{
constexpr pbr::PbrSceneSettings scene{.key = "san_miguel",
                                      .name = "San Miguel",
                                      .description = "Garden courtyard",
                                      .source = "san_miguel/san-miguel.obj",
                                      .cpu_mib = 4096,
                                      .gpu_mib = 4096,
                                      .opening = {"Hacienda / Fountain", {16.3f, 1.7f, 8}, {10.6f, 2.9f, 1}, 57},
                                      .detail = {"Hacienda / Lanterns", {8.2f, 1.67f, 1.6f}, {14, 2.8f, -1.72f}, 55},
                                      .sun_direction = {-0.33f, -1, -0.48f},
                                      .sun_color = {1, 0.93f, 0.79f},
                                      .sun_intensity = 5.7f,
                                      .cascade_splits = {6, 15, 32},
                                      .shadow_distance = 65,
                                      .caster_distance = 38,
                                      .extinction = 0.0065f,
                                      .anisotropy = 0.46f,
                                      .diffuse_ibl = 0.92f,
                                      .specular_ibl = 0.82f,
                                      .min_exposure = 0.075f,
                                      .max_exposure = 4.3f,
                                      .compensation_ev = -0.11f,
                                      .shadow_pages = 2};
constexpr std::array<const char*, 1> sources{scene.source};

std::string source_key(size_t index)
{
    return std::string("template:") + scene.key + ":" + sources[index];
}

omega::importing::AssimpImportSettings import_settings()
{
    omega::importing::AssimpImportSettings settings;
    settings.flip_uvs = true;
    settings.skip_blended_shadows = true;
    settings.require_textures = true;
    settings.workflow = omega::importing::MaterialWorkflow::Phong;
    settings.normal_map_prefix = "N_";
    settings.detect_cutouts = true;
    settings.non_casting_materials = {"material_83", "materialn"};
    return settings;
}
} // namespace

SceneTemplateDesc SanMiguelSceneTemplate::description(const omega::ProjectRuntimeConfig& defaults)
{
    auto desc = pbr::describe_scene(scene, defaults);
    desc.icon_lines = {{2, 21, 22, 21},  {3, 21, 3, 10},   {3, 10, 5, 7},    {5, 7, 8, 6},     {8, 6, 11, 8},
                       {11, 8, 12, 11},  {12, 11, 12, 21}, {12, 11, 13, 8},  {13, 8, 16, 6},   {16, 6, 19, 7},
                       {19, 7, 21, 10},  {21, 10, 21, 21}, {3, 13, 21, 13},  {5, 21, 5, 17},   {5, 17, 7, 15},
                       {7, 15, 9, 17},   {9, 17, 9, 21},   {15, 21, 15, 17}, {15, 17, 17, 15}, {17, 15, 19, 17},
                       {19, 17, 19, 21}, {2, 3, 22, 3}};
    desc.validate_assets = [](const auto& directory)
    {
        for (const auto* path : sources)
            pbr::validate_package(directory, path, scene.name);
    };
    return desc;
}

void SanMiguelSceneTemplate::add_loading_stages(omega::LoadingSequence& sequence, SceneTemplateContext context)
{
    sequence.add_stage({.name = "Resolving template scene assets...",
                        .weight = 0.1f,
                        .thread = omega::LoadingThread::Main,
                        .execute = [this, context](omega::LoadingContext&)
                        {
                            resolve_assets(context);
                        }});

    sequence.add_stage({.name = "Importing template scene assets...",
                        .weight = 6.0f,
                        .thread = omega::LoadingThread::Worker,
                        .execute = [this, context](omega::LoadingContext& loading)
                        {
                            prepare_assets(context, loading);
                        }});
}

void SanMiguelSceneTemplate::resolve_assets(SceneTemplateContext context)
{
    const auto& registry = context.assets.registry();
    for (size_t i = 0; i < sources.size(); ++i)
        if (const auto* entry = registry.find_source(source_key(i)))
            m_prefabs[i] = registry.resolve<omega::PrefabHandle>(entry->id);
}

void SanMiguelSceneTemplate::prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading)
{
    for (size_t i = 0; i < sources.size(); ++i)
    {
        loading.check_cancellation();
        if (!m_prefabs[i])
        {
            pbr::validate_package(context.asset_directory, sources[i], scene.name);
            const auto path = pbr::model_path(context.asset_directory, sources[i]);
            loading.set_status("Importing " + path.filename().string());
            m_prepared[i].emplace(context.importer.prepare(typeid(omega::PrefabHandle), path, import_settings()));
        }
        loading.set_progress(static_cast<float>(i + 1) / static_cast<float>(sources.size()));
    }
}

void SanMiguelSceneTemplate::instantiate(SceneTemplateContext context)
{
    for (size_t i = 0; i < sources.size(); ++i)
    {
        if (!m_prefabs[i])
        {
            if (!m_prepared[i])
                throw std::logic_error("Scene preparation incomplete");
            const auto result = context.importer.commit(std::move(*m_prepared[i]), source_key(i));
            m_prepared[i].reset();
            if (result.size() != 1)
                throw std::runtime_error("Expected one prefab per scene file");
            m_prefabs[i] = omega::PrefabHandle{result.front().index, result.front().generation};
        }
        pbr::copy_credits(context, sources[i]);
        context.prefabs.instantiate(*m_prefabs[i], {}, true);
    }
    pbr::add_view(context, scene.opening, scene.shadow_distance);
    pbr::add_view(context, scene.detail, scene.shadow_distance);
    create_lights(context);
}

void SanMiguelSceneTemplate::create_lights(SceneTemplateContext context)
{
    pbr::add_sun(context, scene);
    pbr::add_lamp(context, {"Portico lantern 1", {7.732f, 3.2067f, -1.7301f}, {1.0f, 0.64f, 0.32f}, 5.1f, 5.2f});
    pbr::add_lamp(context, {"Portico lantern 2", {11.177f, 3.2067f, -1.7301f}, {1.0f, 0.64f, 0.32f}, 5.1f, 5.2f});
    pbr::add_lamp(context, {"Portico lantern 3", {14.649f, 3.2067f, -1.7301f}, {1.0f, 0.64f, 0.32f}, 5.1f, 5.2f});
    pbr::add_lamp(context, {"Portico lantern 4", {18.198f, 3.2067f, -1.7301f}, {1.0f, 0.64f, 0.32f}, 5.1f, 5.2f});
    pbr::add_lamp(context, {"Portico lantern 5", {21.746f, 3.2067f, -1.7301f}, {1.0f, 0.64f, 0.32f}, 5.1f, 5.2f});
    pbr::add_lamp(context, {"Portico lantern 6", {25.1621f, 3.2067f, 1.9809f}, {1.0f, 0.64f, 0.32f}, 5.1f, 5.2f});
    pbr::add_lamp(context, {"Portico lantern 7", {25.1621f, 9.2867f, 1.9809f}, {1.0f, 0.64f, 0.32f}, 5.1f, 5.2f});
}

} // namespace omega_editor
