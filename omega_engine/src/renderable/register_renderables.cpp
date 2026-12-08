#include <omega/renderable/register_renderables.hpp>

#include <omega/material/material_usage_system.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>

namespace omega
{

void register_renderables(MaterialUsageSystem& materials_usage)
{
    materials_usage.register_renderable<PbrOpaqueRenderable>();
}

} // namespace omega