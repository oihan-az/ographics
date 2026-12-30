#include <omega_pbr_editor/scene_template/templates/bistro_interior_scene_template.hpp>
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
constexpr pbr::PbrSceneSettings scene{
    .key = "bistro_interior",
    .name = "Bistro Interior",
    .description = "Evening service",
    .source = "bistro/Bistro_v5_2/BistroInterior.fbx",
    .cpu_mib = 3072,
    .gpu_mib = 3328,
    .opening = {"Dining room / Tables", {0.052f, 1.53f, -1.43f}, {7, 1.99f, -2.22f}, 51},
    .detail = {"Dining room / Bar", {2.6f, 1.48f, -3.2f}, {8.5f, 2.02f, -2.13f}, 44},
    .sun_direction = {0.42f, -0.38f, -1},
    .sun_color = {0.69f, 0.81f, 1},
    .sun_intensity = 1.6f,
    .cascade_splits = {3, 7, 15},
    .shadow_distance = 32,
    .caster_distance = 24,
    .extinction = 0.005f,
    .anisotropy = 0.24f,
    .diffuse_ibl = 0.38f,
    .specular_ibl = 0.75f,
    .min_exposure = 0.2f,
    .max_exposure = 7.0f,
    .compensation_ev = 0.18f,
    .shadow_pages = 3};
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
    // The supplied specular maps have an empty red channel
    settings.specular_packing = omega::importing::SpecularTexturePacking::RoughnessMetallicGB;
    settings.invert_bc5_green = true;
    settings.detect_cutouts = true;
    settings.non_casting_materials = {"MASTER_Glass_Exterior",
                                      "MASTER_Interior_01_Frozen_Glass",
                                      "Paris_Cashregister_Glass",
                                      "Paris_LiquorBottle_01_Glass",
                                      "Paris_LiquorBottle_01_Glass_Wine",
                                      "Paris_LiquorBottle_02_Glass",
                                      "Paris_LiquorBottle_03_Glass",
                                      "Paris_Paintings_Glass",
                                      "TransparentGlass.DoubleSided",
                                      "MASTER_Interior_01_Paris_Lantern",
                                      "Paris_Wall_Bulb_Light"};
    return settings;
}
} // namespace

SceneTemplateDesc BistroInteriorSceneTemplate::description(const omega::ProjectRuntimeConfig& defaults)
{
    auto desc = pbr::describe_scene(scene, defaults);
    desc.icon_lines = {{9, 2, 15, 2},   {12, 2, 12, 7},   {12, 7, 9, 8},   {9, 8, 4, 15},    {4, 15, 20, 15},
                       {20, 15, 15, 8}, {15, 8, 12, 7},   {9, 15, 10, 18}, {10, 18, 14, 18}, {14, 18, 15, 15},
                       {5, 19, 3, 21},  {19, 19, 21, 21}, {12, 20, 12, 22}};
    desc.validate_assets = [](const auto& directory)
    {
        for (const auto* path : sources)
            pbr::validate_package(directory, path, scene.name);
    };
    return desc;
}

void BistroInteriorSceneTemplate::add_loading_stages(omega::LoadingSequence& sequence, SceneTemplateContext context)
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

void BistroInteriorSceneTemplate::resolve_assets(SceneTemplateContext context)
{
    const auto& registry = context.assets.registry();
    for (size_t i = 0; i < sources.size(); ++i)
        if (const auto* entry = registry.find_source(source_key(i)))
            m_prefabs[i] = registry.resolve<omega::PrefabHandle>(entry->id);
}

void BistroInteriorSceneTemplate::prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading)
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

void BistroInteriorSceneTemplate::instantiate(SceneTemplateContext context)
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

void BistroInteriorSceneTemplate::create_lights(SceneTemplateContext context)
{
    pbr::add_sun(context, scene);
    pbr::add_lamp(context, {"Bar pendant 1",
                            {7.2238f, 2.612f, -2.7858f},
                            {1.0f, 0.76f, 0.5f},
                            4.5f,
                            4.5f,
                            omega::Vector3{7.2238f, 0.9f, -2.7858f},
                            42,
                            78});
    pbr::add_lamp(context, {"Bar pendant 2",
                            {8.7974f, 2.612f, -1.9201f},
                            {1.0f, 0.76f, 0.5f},
                            4.5f,
                            4.5f,
                            omega::Vector3{8.7974f, 0.9f, -1.9201f},
                            42,
                            78});
    pbr::add_lamp(context, {"Bar pendant 3",
                            {10.372f, 2.612f, -1.054f},
                            {1.0f, 0.76f, 0.5f},
                            4.5f,
                            4.5f,
                            omega::Vector3{10.372f, 0.9f, -1.054f},
                            42,
                            78});
    pbr::add_lamp(context, {"Bar pendant 4",
                            {6.6239f, 2.612f, -4.2073f},
                            {1.0f, 0.76f, 0.5f},
                            4.5f,
                            4.5f,
                            omega::Vector3{6.6239f, 0.9f, -4.2073f},
                            42,
                            78});

    pbr::add_lamp(context, {.name = "Dining pendant 1",
                            .position = {6.1141f, 2.9793f, -8.4928f},
                            .color = {1.0f, 0.64f, 0.32f},
                            .intensity = 7.0f,
                            .range = 6.0f,
                            .shadow_near_plane = 0.025f});
    pbr::add_lamp(context, {.name = "Dining pendant 2",
                            .position = {4.2492f, 3.125f, -4.9347f},
                            .color = {1.0f, 0.64f, 0.32f},
                            .intensity = 7.0f,
                            .range = 6.0f,
                            .shadow_near_plane = 0.025f});
    pbr::add_lamp(context, {.name = "Dining pendant 3",
                            .position = {5.0007f, 3.125f, -0.5048f},
                            .color = {1.0f, 0.64f, 0.32f},
                            .intensity = 7.0f,
                            .range = 6.0f,
                            .shadow_near_plane = 0.025f});
    pbr::add_lamp(context, {.name = "Dining pendant 4",
                            .position = {7.9835f, 3.125f, 1.0001f},
                            .color = {1.0f, 0.64f, 0.32f},
                            .intensity = 7.0f,
                            .range = 6.0f,
                            .shadow_near_plane = 0.025f});
    pbr::add_lamp(context, {"Wall sconce 1", {1.919f, 2.5433f, -8.1101f}, {1.0f, 0.64f, 0.32f}, 1.8f, 3.0f});
    pbr::add_lamp(context, {"Wall sconce 2", {0.5027f, 2.5433f, -5.5106f}, {1.0f, 0.64f, 0.32f}, 1.8f, 3.0f});
    pbr::add_lamp(context, {"Wall sconce 3", {7.7312f, 2.4745f, -4.6308f}, {1.0f, 0.64f, 0.32f}, 1.8f, 3.0f});
    pbr::add_lamp(context, {"Wall sconce 4", {-0.9453f, 2.5433f, -2.8402f}, {1.0f, 0.64f, 0.32f}, 1.8f, 3.0f});
    pbr::add_lamp(context, {"Wall sconce 5", {0.4119f, 2.5433f, 0.5517f}, {1.0f, 0.64f, 0.32f}, 1.8f, 3.0f});
    pbr::add_lamp(context, {"Wall sconce 6", {3.3585f, 2.5433f, 1.9441f}, {1.0f, 0.64f, 0.32f}, 1.8f, 3.0f});
    pbr::add_lamp(context, {"Wall sconce 7", {6.1743f, 2.5433f, 3.0503f}, {1.0f, 0.64f, 0.32f}, 1.8f, 3.0f});
}

} // namespace omega_editor
