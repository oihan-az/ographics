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
struct ScenePipelineDesc;
class EnvironmentMapGen;

struct AtmosphereBuilder
{
    static constexpr std::string_view id = "omega.atmosphere";
    using Factory = EnvironmentMapGen& (*)(orenderer::RenderPipeline&, const ScenePipelineDesc&,
                                           const AtmosphereSettings&);
};

} // namespace omega

#endif // OMEGA_ATMOSPHERE_BUILDER_HPP
