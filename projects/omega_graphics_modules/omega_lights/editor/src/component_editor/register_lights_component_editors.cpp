#include <omega_lights_editor/icons.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_lights_editor/component_editor/editors/directional_light_editor.hpp>
#include <omega_lights_editor/component_editor/editors/point_light_editor.hpp>
#include <omega_lights_editor/component_editor/editors/spot_light_editor.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_lights/lighting/point_light.hpp>
#include <omega_lights/lighting/spot_light.hpp>

namespace omega_editor
{

void register_lights_component_editors(ComponentEditorRegistry& registry)
{
    registry.register_component<omega::DirectionalLight>("Directional Light", edit_directional_light,
                                                         icons::draw_directional_light, 2, true);
    registry.register_component<omega::PointLight>("Point Light", edit_point_light, icons::draw_point_light, 2, true);
    registry.register_component<omega::SpotLight>("Spot Light", edit_spot_light, icons::draw_spot_light, 2, true);
}

} // namespace omega_editor
