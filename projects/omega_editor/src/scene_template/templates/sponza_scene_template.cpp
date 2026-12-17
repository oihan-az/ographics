#include <omega_editor/scene_template/templates/sponza_scene_template.hpp>

#include <omega_editor/scene_template/default_scene_environment.hpp>

#include <omega/assets/model_importer.hpp>
#include <omega/model/model_system.hpp>
#include <omega/project/assets/project_asset_system.hpp>
#include <omega/core/loading/loading_sequence.hpp>
#include <omega/core/entity/entity_system.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/transform/transform.hpp>
#include <omega/lighting/point_light.hpp>
#include <omega/lighting/spot_light.hpp>
#include <omega/shadows/point_shadow.hpp>
#include <omega/shadows/spot_shadow.hpp>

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
        m_model = registry.resolve<omega::ModelHandle>(entry->id);
}

void SponzaSceneTemplate::prepare_assets(SceneTemplateContext context, omega::LoadingContext& loading)
{
    if (m_model)
    {
        loading.set_status("Using project template assets...");
        loading.set_progress(1.0f);
        return;
    }

    loading.set_status("Importing scene geometry and textures...");
    auto imported = context.importer.import(context.asset_directory / model_asset);

    loading.check_cancellation();
    loading.set_progress(0.65f);
    loading.set_status("Preparing processed assets...");
    loading.set_indeterminate(true);

    m_prepared_model.emplace(context.models.prepare(std::move(imported)));

    loading.check_cancellation();
    loading.set_progress(1.0f);
}

void SponzaSceneTemplate::instantiate(SceneTemplateContext context)
{
    if (!m_model)
    {
        if (!m_prepared_model)
            throw std::logic_error("Initial scene has not been prepared");

        m_model = context.models.register_model(std::move(*m_prepared_model));
        m_prepared_model.reset();

        if (context.assets.is_open())
            context.assets.persist(omega::AssetId::from(*m_model), context.models, source_key);
    }

    omega::Entity root;
    if (!context.models.instantiate(*m_model, root))
        throw std::runtime_error("Failed to instantiate initial scene");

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
