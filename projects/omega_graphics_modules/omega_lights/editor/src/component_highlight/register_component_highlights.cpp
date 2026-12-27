#include <omega_editor/component_highlight/component_highlight_registry.hpp>

#include <omega_lights_editor/component_highlight/highlights/directional_light_highlight.hpp>
#include <omega_lights_editor/component_highlight/highlights/point_light_highlight.hpp>
#include <omega_lights_editor/component_highlight/highlights/spot_light_highlight.hpp>

#include <omega_lights/lighting/directional_light.hpp>
#include <omega_lights/lighting/point_light.hpp>
#include <omega_lights/lighting/spot_light.hpp>

namespace omega_editor
{

void register_pbr_component_highlights(ComponentHighlightRegistry& registry)
{
    registry.register_component<omega::PointLight>(highlight_point_light);

    registry.register_component<omega::SpotLight>(highlight_spot_light);

    registry.register_component<omega::DirectionalLight>(highlight_directional_light);
}

} // namespace omega_editor
