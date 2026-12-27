#ifndef OMEGA_SHADOW_DEBUG_RESOURCES_HPP
#define OMEGA_SHADOW_DEBUG_RESOURCES_HPP

namespace orendergraph
{
template <typename TContext> class RenderGraphNode;
struct ResourceSetContext;
} // namespace orendergraph

namespace omega
{

class IShadowDataProvider;
class ILightDataProvider;

// Descriptor sets and their producer nodes are owned by the active render graph
struct ShadowDebugResources
{
    const IShadowDataProvider* shadows = nullptr;
    const ILightDataProvider* lights = nullptr;
    const orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* shadow_node = nullptr;
    const orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* light_node = nullptr;
};

} // namespace omega

#endif // OMEGA_SHADOW_DEBUG_RESOURCES_HPP
