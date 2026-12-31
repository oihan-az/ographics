#ifndef OMEGA_ATMOSPHERE_BUILDER_HPP
#define OMEGA_ATMOSPHERE_BUILDER_HPP

#include <string_view>

namespace orenderer
{
class RenderPipeline;
} // namespace orenderer

namespace omega
{

struct AtmosphereSettings;
struct DirectionalLight;
template <typename T> struct GpuComponentData;
struct ScenePipelineImage;
struct ScenePipelineDesc;
class EnvironmentMapGen;

struct AtmosphereBuilder
{
    static constexpr std::string_view id = "omega.atmosphere";
    using Factory = EnvironmentMapGen& (*)(orenderer::RenderPipeline&, const ScenePipelineDesc&,
                                           const AtmosphereSettings&);
};

// Bake a fixed sky without a scene, camera or entity lookup
struct StaticAtmosphereBuilder
{
    static constexpr std::string_view id = "omega.atmosphere.static";
    using Factory = ScenePipelineImage (*)(orenderer::RenderPipeline&, const AtmosphereSettings&,
                                           const GpuComponentData<DirectionalLight>& sun);
};

} // namespace omega

#endif // OMEGA_ATMOSPHERE_BUILDER_HPP
