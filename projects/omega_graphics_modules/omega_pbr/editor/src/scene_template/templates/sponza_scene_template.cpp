#include <omega_pbr_editor/scene_template/templates/sponza_scene_template.hpp>

#include <omega_pbr_editor/scene_template/default_scene_environment.hpp>

#include <omega_scene/prefab/prefab_system.hpp>
#include <omega/project/assets/project_asset_system.hpp>
#include <omega/core/loading/loading_sequence.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_lights/lighting/point_light.hpp>
#include <omega_lights/lighting/spot_light.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>

#include <stdexcept>
#include <utility>

namespace omega_editor
{

namespace
{

constexpr auto source_key = "template:sponza";
constexpr auto model_asset = "models/sponza_glTF/Sponza.gltf";

} // namespace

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
    if (const auto* entry = registry.find_source(source_key))
        m_prefab = registry.resolve<omega::PrefabHandle>(entry->id);
}

void SponzaSceneTemplate::prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading)
{
    if (m_prefab)
    {
        loading.set_status("Using project template assets...");
        loading.set_progress(1.0f);
        return;
    }

    loading.set_status("Importing scene geometry and textures...");
    m_prepared.emplace(context.importer.prepare(typeid(omega::PrefabHandle), context.asset_directory / model_asset));

    loading.check_cancellation();
    loading.set_progress(1.0f);
}

void SponzaSceneTemplate::instantiate(SceneTemplateContext context)
{
    if (!m_prefab)
    {
        if (!m_prepared)
            throw std::logic_error("Initial scene has not been prepared");

        const auto imported = context.importer.commit(std::move(*m_prepared), source_key);
        m_prepared.reset();
        if (imported.size() != 1)
            throw std::runtime_error("Template import did not produce a prefab");
        m_prefab = omega::PrefabHandle{imported.front().index, imported.front().generation};
    }

    context.prefabs.instantiate(*m_prefab, {}, true);

    create_default_scene_environment(context.entities, context.components);
    create_lights(context);
}

void SponzaSceneTemplate::create_lights(SceneTemplateContext context)
{
    auto& entities = context.entities;

    auto& components = context.components;

    // Point light
    const omega::Entity point_light = entities.create_entity();

    {
        omega::Transform transform;

        transform.position = {6.0f, 1.0f, 0.0f};

        components.add(point_light, transform);

        omega::PointLight light;

        light.color = {1.0f, 0.2f, 0.2f};
        light.intensity = 5.0f;
        light.range = 8.0f;

        components.add(point_light, light);

        components.add(point_light, omega::PointShadow{});
    }

    // Spot light
    const omega::Entity spot_light = entities.create_entity();

    {
        omega::Transform transform;

        transform.position = {5.0f, 1.4f, 0.0f};

        transform.rotation = omega::Quaternion{1.0f, 0.0f, 0.0f, 0.0f};

        components.add(spot_light, transform);

        omega::SpotLight light;

        light.color = {0.2f, 1.0f, 0.2f};

        light.intensity = 30.0f;
        light.range = 6.0f;

        light.inner_angle = omega::radians(20.0f);
        light.outer_angle = omega::radians(35.0f);

        components.add(spot_light, light);

        components.add(spot_light, omega::SpotShadow{});
    }
}

} // namespace omega_editor
