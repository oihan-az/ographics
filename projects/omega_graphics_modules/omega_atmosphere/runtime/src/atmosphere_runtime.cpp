#include <omega_atmosphere/atmosphere/atmosphere_builder.hpp>
#include <omega_atmosphere/features/environment/environment_map_gen.hpp>
#include <omega_atmosphere/runtime.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <orenderer/render_pipeline.hpp>

namespace omega
{
namespace
{

EnvironmentMapGen& build_atmosphere(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& scene,
                                    const AtmosphereSettings& settings)
{
    const EnvironmentMapGenDesc desc{scene.camera,     settings,       scene.entities, scene.components,
                                     scene.transforms, scene.graphics, scene.scene};
    return pipeline.add_feature<EnvironmentMapGen>(desc, "Atmosphere");
}

struct StaticAtmosphereDesc
{
    int resolution;
    std::optional<GpuAtmosphereData> constants;
};

class StaticAtmosphereMap final : public AtmosphereCubemap
{
  public:
    explicit StaticAtmosphereMap(const StaticAtmosphereDesc& desc) : m_desc(desc) {}

    void build(orenderer::RenderFeatureContext& ctx) override
    {
        // The fixed input needs no execution key. The graph runs this node once
        build_cubemap(ctx, m_desc.resolution);
    }

  private:
    std::optional<GpuAtmosphereData> atmosphere_data() const override { return m_desc.constants; }

    const StaticAtmosphereDesc m_desc;
};

ScenePipelineImage build_static_atmosphere(orenderer::RenderPipeline& pipeline, const AtmosphereSettings& settings,
                                           const GpuComponentData<DirectionalLight>& sun)
{
    StaticAtmosphereDesc desc{settings.cubemap_resolution, std::nullopt};
    if (settings.enabled)
        desc.constants = gpu_atmosphere_data(settings, sun, Vector3(0.0f));

    auto& sky = pipeline.add_feature<StaticAtmosphereMap>(desc, "Static Atmosphere");
    return {sky.environment_map(), sky.environment_map_view()};
}

} // namespace

void register_atmosphere_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem& graphics)
{
    graphics.scene_pipelines().register_builder<AtmosphereBuilder>(build_atmosphere);
    graphics.scene_pipelines().register_builder<StaticAtmosphereBuilder>(build_static_atmosphere);
}

} // namespace omega
