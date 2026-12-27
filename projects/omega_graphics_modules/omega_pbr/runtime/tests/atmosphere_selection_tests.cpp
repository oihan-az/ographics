#include <omega_atmosphere/features/environment/atmosphere_selection.hpp>
#include <omega_scene/scene/scene.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline_configuration.hpp>
#include <nlohmann/json.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega/core/event/event_system.hpp>

#include <exception>
#include <iostream>
#include <stdexcept>

namespace
{

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void test_atmosphere_selection()
{
    omega::EventSystem events;
    omega::EntitySystem entities(events);
    omega::ComponentSystem components(events, entities);

    const auto commit = [&]()
    {
        events.swap_all_buffers();
        entities.update();
        components.update();
    };

    omega::Scene scene;
    const auto first = entities.create_entity();
    const auto second = entities.create_entity();
    const auto id = scene.track(second);
    scene.track(first);
    require(components.add(first, omega::DirectionalLight{}), "First sun");
    require(components.add(second, omega::DirectionalLight{}), "Second sun");
    commit();
    const auto select = [&](std::string_view uuid)
    {
        return omega::resolve_atmosphere_sun(entities, components, &scene, uuid);
    };
    require(select("") == first && select(id) == second, "Sun selection");
    require(!omega::resolve_atmosphere_sun(entities, components, nullptr, id).is_valid(), "Missing scene");
    omega::PbrPipelineConfiguration config;
    config.atmosphere.sun_id = id;
    config.atmosphere.view_samples = 17;
    config.atmosphere.ground_offset = 4.0f;
    const auto json = omega::encode_pbr_pipeline_configuration(config);
    const auto settings = omega::decode_pbr_pipeline_configuration(json).atmosphere;
    require(settings.sun_id == id && settings.view_samples == 17 && settings.ground_offset == 4.0f,
            "Atmosphere did not round trip");
    scene.untrack(second);
    require(!select(id).is_valid(), "Untracked sun");
    scene.track(second);
    require(!select(id).is_valid(), "Stale UUID rebound");
    require(components.remove<omega::DirectionalLight>(first), "Remove sun");
    commit();
    require(select("") == second, "Automatic selection after removal");
    auto invalid = json;
    invalid["atmosphere"]["sun_samples"] = 0;
    try
    {
        omega::decode_pbr_pipeline_configuration(invalid);
    }
    catch (const std::invalid_argument&)
    {
        return;
    }
    throw std::runtime_error("Invalid integration settings accepted");
}

void test_composed_settings()
{
    omega::PbrPipelineConfiguration config{};
    config.ibl.enabled = false;
    config.ibl.specular_samples = 64;
    config.shadow_lod.min_resolution = 256;
    config.shadow_page_budget = 1;
    config.fog.grid.tile_size = 16;
    const auto json = omega::encode_pbr_pipeline_configuration(config);
    const auto restored = omega::decode_pbr_pipeline_configuration(json);
    require(!restored.ibl.enabled && restored.ibl.specular_samples == 64, "IBL settings changed");
    require(restored.shadow_lod.min_resolution == 256 && restored.shadow_page_budget == 1, "Shadow settings changed");
    require(restored.fog.grid.tile_size == 16, "Fog settings changed");
    require(omega::encode_pbr_pipeline_configuration(restored) == json, "Pipeline settings did not round trip");
    auto invalid = json;
    invalid["shadow_maps"]["page_budget"] = 0;
    try
    {
        omega::decode_pbr_pipeline_configuration(invalid);
    }
    catch (const std::invalid_argument&)
    {
        return;
    }
    throw std::runtime_error("Invalid page budget accepted");
}

} // namespace

int main()
{
    try
    {
        test_atmosphere_selection();
        test_composed_settings();
        std::cout << "Atmosphere selection tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
