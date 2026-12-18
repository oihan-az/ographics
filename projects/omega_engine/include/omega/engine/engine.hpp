#ifndef OMEGA_ENGINE_HPP
#define OMEGA_ENGINE_HPP

#include <omega/engine/runtime_module.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega/core/performance/performance_system.hpp>

#include <omega_scene/transform/transform_system.hpp>
#include <omega_graphics/camera/camera_system.hpp>

#include <omega/platform/platform_system.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_project/project_system.hpp>
#include <omega/project/assets/project_asset_system.hpp>
#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>

#include <cstdint>
#include <vector>

namespace omega
{

struct EngineDesc
{
    std::string application_name = "Omega Engine";

    oplatform::WindowDesc window;

    uint32_t max_frames_in_flight = 2;
    std::vector<RuntimeModule> runtime_modules;
};

class Engine
{
  public:
    Engine(const EngineDesc& desc);

    void initialize();
    void update();
    void render();
    bool start_frame();
    void end_frame();
    void wait();

    bool should_close() const;

    EventSystem& events();
    EntitySystem& entities();
    HierarchySystem& hierarchy();
    ComponentSystem& components();
    ComponentSerializationRegistry& component_serializers();
    TransformSystem& transforms();
    CameraSystem& cameras();
    PlatformSystem& platform();
    GraphicsSystem& graphics();
    ProjectSystem& projects();
    AssetSerializationRegistry& asset_serializers();
    ProjectAssetSystem& project_assets();
    PrefabSystem& prefabs();
    PerformanceSystem& performance();

  private:
    EventSystem m_events;
    EntitySystem m_entities;
    HierarchySystem m_hierarchy;
    ComponentSystem m_components;
    ComponentSerializationRegistry m_component_serializers;
    TransformSystem m_transforms;
    CameraSystem m_cameras;
    PlatformSystem m_platform;
    PerformanceSystem m_performance;
    ProjectSystem m_projects;
    GraphicsSystem m_graphics;
    AssetSerializationRegistry m_asset_serializers;
    PrefabSystem m_prefabs;
    ProjectAssetSystem m_project_assets;
};

} // namespace omega

#endif // OMEGA_ENGINE_HPP
