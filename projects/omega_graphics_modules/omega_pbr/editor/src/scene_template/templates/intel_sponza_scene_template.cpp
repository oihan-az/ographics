#include <omega_pbr_editor/scene_template/templates/intel_sponza_scene_template.hpp>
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
    .key = "intel_sponza",
    .name = "Intel New Sponza",
    .description = "Curtains and ivy",
    .source = "intel_sponza/main_sponza/NewSponza_Main_glTF_003.gltf",
    .cpu_mib = 8192,
    .gpu_mib = 8192,
    .opening = {"Palace / Arcade", {-8.807f, 1.592f, -0.858f}, {-3.004f, 2.762f, 0.237f}, 54},
    .detail = {"Palace / Loggia", {10.531f, 7.353f, 1.528f}, {0, 6.7f, 0.1f}, 56},
    .sun_direction = {0.54f, -1, 0},
    .sun_color = {1, 0.86f, 0.68f},
    .sun_intensity = 6.1f,
    .cascade_splits = {6, 15, 30},
    .shadow_distance = 55,
    .caster_distance = 40,
    .extinction = 0.009f,
    .anisotropy = 0.57f,
    .diffuse_ibl = 0.73f,
    .specular_ibl = 0.86f,
    .min_exposure = 0.09f,
    .max_exposure = 4.5f,
    .compensation_ev = -0.14f,
    .shadow_pages = 4};
constexpr std::array<const char*, 3> sources{scene.source, "intel_curtains/pkg_a_curtains/NewSponza_Curtains_glTF.gltf",
                                             "intel_ivy/pkg_b_ivy/NewSponza_IvyGrowth_glTF.gltf"};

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
    // The translucent dirt overlay obscures the stone when rendered as an opaque surface
    settings.excluded_materials = {"dirt_decal"};
    settings.non_casting_materials = {"glass", "lamp_glass_01", "light_bulb"};
    return settings;
}
} // namespace

SceneTemplateDesc IntelSponzaSceneTemplate::description(const omega::ProjectRuntimeConfig& defaults)
{
    auto desc = pbr::describe_scene(scene, defaults);
    desc.icon_lines = {{2, 3, 22, 3},    {22, 3, 22, 21}, {22, 21, 17, 21}, {17, 21, 19, 14}, {19, 14, 15, 10},
                       {15, 10, 12, 4},  {12, 4, 9, 10},  {9, 10, 5, 14},   {5, 14, 7, 21},   {7, 21, 2, 21},
                       {2, 21, 2, 3},    {3, 14, 6, 14},  {18, 14, 21, 14}, {9, 20, 9, 15},   {9, 15, 12, 12},
                       {12, 12, 15, 15}, {15, 15, 15, 20}};
    desc.validate_assets = [](const auto& directory)
    {
        for (const auto* path : sources)
            pbr::validate_package(directory, path, scene.name);
    };
    return desc;
}

void IntelSponzaSceneTemplate::add_loading_stages(omega::LoadingSequence& sequence, SceneTemplateContext context)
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

void IntelSponzaSceneTemplate::resolve_assets(SceneTemplateContext context)
{
    const auto& registry = context.assets.registry();
    for (size_t i = 0; i < sources.size(); ++i)
        if (const auto* entry = registry.find_source(source_key(i)))
            m_prefabs[i] = registry.resolve<omega::PrefabHandle>(entry->id);
}

void IntelSponzaSceneTemplate::prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading)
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

void IntelSponzaSceneTemplate::instantiate(SceneTemplateContext context)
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

void IntelSponzaSceneTemplate::create_lights(SceneTemplateContext context)
{
    pbr::add_sun(context, scene);
    pbr::add_lamp(context, {"Gallery lamp 1", {15.6105f, 3.278f, -0.9201f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 2", {-1.8535f, 4.2367f, -4.7961f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 3", {2.1822f, 4.2367f, -4.7966f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 4", {6.1454f, 4.2367f, -4.7961f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 5", {10.0262f, 4.2367f, -4.7957f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 6", {-5.9232f, 4.2367f, -4.7946f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 7", {-9.8265f, 4.2367f, -4.7942f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 8", {-13.5989f, 3.9773f, 0.0636f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 9", {-1.8535f, 4.2367f, 4.7388f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 10", {-5.9232f, 4.2367f, 4.7403f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 11", {-9.8265f, 4.2367f, 4.7407f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 12", {10.157f, 4.2367f, 4.7433f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 13", {2.1822f, 4.2367f, 4.7383f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 14", {6.1454f, 4.2367f, 4.7388f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 15", {10.0648f, 9.3967f, 4.7212f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 16", {2.1633f, 9.3967f, 4.6654f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 17", {-5.8485f, 9.3967f, 4.6704f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 18", {-9.7744f, 9.3967f, 4.7396f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 19", {2.1636f, 9.3967f, -4.6942f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 20", {-5.8535f, 9.3967f, -4.6623f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 21", {-9.7548f, 9.3967f, -4.7267f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
    pbr::add_lamp(context, {"Gallery lamp 22", {10.0655f, 9.3967f, -4.7236f}, {1.0f, 0.64f, 0.32f}, 6.2f, 5.5f});
}

} // namespace omega_editor
