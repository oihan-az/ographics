#include <omega/renderable/register_renderables.hpp>

#include <omega/graphics/assets/graphics_asset_usage_system.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>

namespace omega
{

void register_renderables(GraphicsAssetUsageSystem& usage)
{
    usage.register_component<PbrOpaqueRenderable>(
        [](const auto& renderable, auto&& visit)
        {
            visit(renderable.mesh);
            visit(renderable.material);
        });
}

} // namespace omega
