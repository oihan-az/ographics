#include <omega_pbr_editor/scene_template/templates/sponza_scene_template.hpp>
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
constexpr pbr::PbrSceneSettings scene{.key = "sponza",
                                      .name = "Sponza",
                                      .description = "Sunlit atrium",
                                      .source = "sponza/Sponza.gltf",
                                      .cpu_mib = 1024,
                                      .gpu_mib = 1024,
                                      .opening = {"Atrium / Nave", {-8.4f, 1.55f, -0.28f}, {2.7f, 3.75f, -0.28f}, 57},
                                      .detail = {"Atrium / Drapery", {7.7f, 1.48f, -1.12f}, {-2, 2.37f, 0.16f}, 51},
                                      .sun_direction = {0.39f, -1, 0},
                                      .sun_color = {1, 0.91f, 0.77f},
                                      .sun_intensity = 5.2f,
                                      .cascade_splits = {5, 12, 24},
                                      .shadow_distance = 45,
                                      .caster_distance = 32,
                                      .extinction = 0.013f,
                                      .anisotropy = 0.52f,
                                      .diffuse_ibl = 0.82f,
                                      .specular_ibl = 0.91f,
                                      .min_exposure = 0.12f,
                                      .max_exposure = 5.5f,
                                      .compensation_ev = 0.12f,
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
    return settings;
}
} // namespace

SceneTemplateDesc SponzaSceneTemplate::description(const omega::ProjectRuntimeConfig& defaults)
{
    auto desc = pbr::describe_scene(scene, defaults);
    desc.icon_lines = {{2, 21, 22, 21},  {3, 21, 3, 6},  {3, 6, 12, 2},   {12, 2, 21, 6}, {21, 6, 21, 21},
                       {7, 21, 7, 12},   {7, 12, 9, 9},  {9, 9, 12, 8},   {12, 8, 15, 9}, {15, 9, 17, 12},
                       {17, 12, 17, 21}, {3, 14, 7, 14}, {17, 14, 21, 14}};
    desc.validate_assets = [](const auto& directory)
    {
        for (const auto* path : sources)
            pbr::validate_package(directory, path, scene.name);
    };
    return desc;
}

void SponzaSceneTemplate::add_loading_stages(omega::LoadingSequence& sequence, SceneTemplateContext context)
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

void SponzaSceneTemplate::resolve_assets(SceneTemplateContext context)
{
    const auto& registry = context.assets.registry();
    for (size_t i = 0; i < sources.size(); ++i)
        if (const auto* entry = registry.find_source(source_key(i)))
            m_prefabs[i] = registry.resolve<omega::PrefabHandle>(entry->id);
}

void SponzaSceneTemplate::prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading)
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

void SponzaSceneTemplate::instantiate(SceneTemplateContext context)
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

void SponzaSceneTemplate::create_lights(SceneTemplateContext context)
{
    pbr::add_sun(context, scene);
    // Include the nearby metalwork in each brazier shadow
    pbr::add_lamp(context, {.name = "Brazier 1",
                            .position = {3.9011f, 1.026f, -1.7646f},
                            .color = {1.0f, 0.64f, 0.32f},
                            .intensity = 3.4f,
                            .range = 4.0f,
                            .shadow_near_plane = 0.02f});
    pbr::add_lamp(context, {.name = "Brazier 2",
                            .position = {3.9011f, 1.026f, 1.1538f},
                            .color = {1.0f, 0.64f, 0.32f},
                            .intensity = 3.4f,
                            .range = 4.0f,
                            .shadow_near_plane = 0.02f});
    pbr::add_lamp(context, {.name = "Brazier 3",
                            .position = {-4.9536f, 1.026f, -1.7646f},
                            .color = {1.0f, 0.64f, 0.32f},
                            .intensity = 3.4f,
                            .range = 4.0f,
                            .shadow_near_plane = 0.02f});
    pbr::add_lamp(context, {.name = "Brazier 4",
                            .position = {-4.9536f, 1.026f, 1.1538f},
                            .color = {1.0f, 0.64f, 0.32f},
                            .intensity = 3.4f,
                            .range = 4.0f,
                            .shadow_near_plane = 0.02f});
}

} // namespace omega_editor
