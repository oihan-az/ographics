#ifndef OMEGA_ENVIRONMENT_MAP_GEN_HPP
#define OMEGA_ENVIRONMENT_MAP_GEN_HPP

#include <orenderer/render_feature.hpp>

#include <orendergraph/resource_handle.hpp>

#include <omega_ecs/entity/entity.hpp>
#include <omega_atmosphere/atmosphere/atmosphere.hpp>

#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

namespace orendergraph
{
class RenderGraph;
template <typename TContext> class RenderGraphNode;
struct ComputeContext;
} // namespace orendergraph

namespace omega
{

class Scene;
class EntitySystem;
class ComponentSystem;
class TransformSystem;
class GraphicsSystem;

struct EnvironmentMapGenDesc
{
    Entity camera;
    AtmosphereSettings atmosphere;
    const EntitySystem& entities;

    ComponentSystem& components;
    TransformSystem& transforms;
    GraphicsSystem& graphics;
    const Scene* scene;
};

class EnvironmentMapGen : public orenderer::IRenderFeature
{
  public:
    explicit EnvironmentMapGen(const EnvironmentMapGenDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    void set_camera(Entity camera) { m_desc.camera = camera; }
    Entity camera() const { return m_desc.camera; }
    const AtmosphereSettings& settings() const { return m_desc.atmosphere; }
    void set_settings(const AtmosphereSettings& settings);
    bool take_pipeline_rebuild_request() override;
    int active_resolution() const { return m_active_resolution; }
    const Scene* scene() const { return m_desc.scene; }
    const ComponentSystem& components() const { return m_desc.components; }
    Entity sun() const;

    orendergraph::ResourceHandle<ogfx::Image> environment_map() const { return m_environment_map; }

    orendergraph::ResourceHandle<ogfx::ImageView> environment_map_view() const { return m_environment_map_view; }

  private:
    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    EnvironmentMapGenDesc m_desc;
    int m_active_resolution = 0;
    bool m_rebuild_requested = false;

    orendergraph::ResourceHandle<ogfx::Image> m_environment_map;
    orendergraph::ResourceHandle<ogfx::ImageView> m_environment_map_storage_view;
    orendergraph::ResourceHandle<ogfx::ImageView> m_environment_map_view;

    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_environment_node = nullptr;
};

} // namespace omega

#endif // OMEGA_ENVIRONMENT_MAP_GEN_HPP
