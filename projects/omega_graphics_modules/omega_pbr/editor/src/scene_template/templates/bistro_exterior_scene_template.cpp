#include <omega_pbr_editor/scene_template/templates/bistro_exterior_scene_template.hpp>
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
constexpr pbr::PbrSceneSettings scene{.key = "bistro_exterior",
                                      .name = "Bistro Exterior",
                                      .description = "Cafe terrace",
                                      .source = "bistro/Bistro_v5_2/BistroExterior.fbx",
                                      .cpu_mib = 5120,
                                      .gpu_mib = 5632,
                                      .opening = {"Bistro / Terrace", {-10.4f, 2.72f, -17.8f}, {-1, 3.75f, -4.7f}, 53},
                                      .detail = {"Bistro / Street", {14.612f, 4.293f, -41.809f}, {5, 2.2f, -13}, 52},
                                      .sun_direction = {0.46f, -1, 0.68f},
                                      .sun_color = {1, 0.79f, 0.58f},
                                      .sun_intensity = 4.4f,
                                      .cascade_splits = {10, 28, 60},
                                      .shadow_distance = 120,
                                      .caster_distance = 72,
                                      .extinction = 0.0032f,
                                      .anisotropy = 0.42f,
                                      .diffuse_ibl = 1.47f,
                                      .specular_ibl = 1.16f,
                                      .min_exposure = 0.085f,
                                      .max_exposure = 3.6f,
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
    settings.non_casting_materials = {"MASTER_Frosted_Glass",      "MASTER_Glass_Dirty",
                                      "MASTER_Glass_Dirty_MASKED", "MASTER_Glass_Exterior",
                                      "MenuSign_02_Glass",         "Paris_LiquorBottle_01_Glass_Wine",
                                      "Spotlight_Glass_Emissive",  "Vespa_Odometer_Glass",
                                      "Emissive_StreetLight",      "LanternEmissive"};
    return settings;
}
} // namespace

SceneTemplateDesc BistroExteriorSceneTemplate::description(const omega::ProjectRuntimeConfig& defaults)
{
    auto desc = pbr::describe_scene(scene, defaults);
    desc.icon_lines = {{2, 11, 5, 4},   {5, 4, 19, 4},    {19, 4, 22, 11},  {22, 11, 2, 11},
                       {4, 11, 4, 21},  {4, 21, 20, 21},  {20, 21, 20, 11}, {9, 4, 8, 11},
                       {15, 4, 16, 11}, {12, 21, 12, 14}, {12, 14, 17, 14}, {17, 14, 17, 21},
                       {6, 14, 10, 14}, {10, 14, 10, 17}, {10, 17, 6, 17},  {6, 17, 6, 14}};
    desc.validate_assets = [](const auto& directory)
    {
        for (const auto* path : sources)
            pbr::validate_package(directory, path, scene.name);
    };
    return desc;
}

void BistroExteriorSceneTemplate::add_loading_stages(omega::LoadingSequence& sequence, SceneTemplateContext context)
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

void BistroExteriorSceneTemplate::resolve_assets(SceneTemplateContext context)
{
    const auto& registry = context.assets.registry();
    for (size_t i = 0; i < sources.size(); ++i)
        if (const auto* entry = registry.find_source(source_key(i)))
            m_prefabs[i] = registry.resolve<omega::PrefabHandle>(entry->id);
}

void BistroExteriorSceneTemplate::prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading)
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

void BistroExteriorSceneTemplate::instantiate(SceneTemplateContext context)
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

void BistroExteriorSceneTemplate::create_lights(SceneTemplateContext context)
{
    pbr::add_sun(context, scene);
    pbr::add_lamp(context, {"Street downlight 1",
                            {11.6226f, 5.1685f, -27.0128f},
                            {1.0f, 0.76f, 0.5f},
                            14.0f,
                            7.0f,
                            omega::Vector3{11.6226f, 0.9f, -27.0128f},
                            42,
                            78});
    pbr::add_lamp(context, {"Street downlight 2",
                            {5.7972f, 5.1685f, -19.8276f},
                            {1.0f, 0.76f, 0.5f},
                            14.0f,
                            7.0f,
                            omega::Vector3{5.7972f, 0.9f, -19.8276f},
                            42,
                            78});
    pbr::add_lamp(context, {"Street lantern 1", {7.195f, 3.8701f, 5.213f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 2", {2.5791f, 3.892f, 3.385f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 3", {-1.7026f, 3.8842f, -7.6955f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 4", {-3.3937f, 6.6317f, -29.2504f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 5", {14.371f, 7.1514f, -32.1331f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 6", {-3.3413f, 6.9287f, 7.4406f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 7", {5.9765f, 6.9287f, -34.0145f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 8", {-6.9315f, 6.9207f, -6.7047f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 9", {0.0329f, 3.8324f, -11.7315f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
    pbr::add_lamp(context, {"Street lantern 10", {11.4569f, 3.8549f, 6.5873f}, {1.0f, 0.64f, 0.32f}, 12.0f, 6.5f});
}

} // namespace omega_editor
