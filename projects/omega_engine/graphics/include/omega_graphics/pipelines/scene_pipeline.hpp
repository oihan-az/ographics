#ifndef OMEGA_SCENE_PIPELINE_HPP
#define OMEGA_SCENE_PIPELINE_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega_graphics/camera/camera_type.hpp>
#include <omega_graphics/pipelines/render_debug_resources.hpp>

#include <orendergraph/resource_handle.hpp>

#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <optional>
#include <nlohmann/json.hpp>

namespace orenderer
{
class RenderPipeline;
} // namespace orenderer

namespace omega
{

class Scene;
class EntitySystem;
class ComponentSystem;
class EventSystem;
class TransformSystem;
class CameraSystem;
class GraphicsSystem;
class AssetUsageContext;

struct ScenePipelineDesc
{
    Entity camera;
    CameraType camera_type;

    EntitySystem& entities;
    ComponentSystem& components;
    EventSystem& events;
    TransformSystem& transforms;
    CameraSystem& cameras;
    GraphicsSystem& graphics;
    const Scene* scene = nullptr;
};

struct SceneFrameContext
{
    Entity camera;
    CameraType camera_type;
    float delta_time = 0.0f;
};

struct ScenePipelineImage
{
    orendergraph::ResourceHandle<ogfx::Image> image;
    orendergraph::ResourceHandle<ogfx::ImageView> view;
};

struct ScenePipelineOutput
{
    // Display-ready RGBA8_UNORM color. Supports storage, color attachment
    // and transfer source operations for composition and presentation
    ScenePipelineImage color;

    // Optional D32_FLOAT scene depth, matching the color extent and view
    // When provided, uses the engine's projection/depth convention
    std::optional<ScenePipelineImage> depth;
};

// A scene pipeline contributes features to the application's render graph
// The owning application pipeline keeps this object alive while its graph can execute
// A scene pipeline instance is built only once
class IScenePipeline
{
  public:
    IScenePipeline() = default;
    virtual ~IScenePipeline() = default;

    IScenePipeline(const IScenePipeline&) = delete;
    IScenePipeline& operator=(const IScenePipeline&) = delete;

    // Pipeline implementations own the schema of their project configuration
    virtual void configure(const nlohmann::json&) {}
    virtual nlohmann::json configuration() const { return nullptr; }

    virtual void build(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& desc) = 0;
    virtual void prepare(AssetUsageContext& usage) = 0;
    virtual void update(const SceneFrameContext& frame) = 0;
    virtual ScenePipelineOutput output() const = 0;

    const RenderDebugResources& debug_resources() const { return m_debug_resources; }

  protected:
    template <typename T> void publish_debug_resources(T resources) { m_debug_resources.publish(std::move(resources)); }

  private:
    RenderDebugResources m_debug_resources;
};

} // namespace omega

#endif // OMEGA_SCENE_PIPELINE_HPP
