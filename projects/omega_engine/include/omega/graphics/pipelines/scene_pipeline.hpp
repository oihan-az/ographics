#ifndef OMEGA_SCENE_PIPELINE_HPP
#define OMEGA_SCENE_PIPELINE_HPP

#include <omega/core/entity/entity.hpp>
#include <omega/camera/camera_type.hpp>

#include <orendergraph/resource_handle.hpp>

#include <optional>

namespace ogfx
{
class Image;
class ImageView;
} // namespace ogfx

namespace orenderer
{
class RenderPipeline;
} // namespace orenderer

namespace omega
{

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
    Entity atmosphere;

    ComponentSystem& components;
    EventSystem& events;
    TransformSystem& transforms;
    CameraSystem& cameras;
    GraphicsSystem& graphics;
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

    virtual void build(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& desc) = 0;
    virtual void prepare(AssetUsageContext& usage) = 0;
    virtual void update(const SceneFrameContext& frame) = 0;
    virtual ScenePipelineOutput output() const = 0;
};

} // namespace omega

#endif // OMEGA_SCENE_PIPELINE_HPP
