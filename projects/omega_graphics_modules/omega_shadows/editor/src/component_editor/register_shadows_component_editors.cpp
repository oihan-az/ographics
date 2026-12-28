#include <omega_shadows_editor/icons.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_shadows_editor/component_editor/editors/directional_shadow_editor.hpp>
#include <omega_shadows_editor/component_editor/editors/point_shadow_editor.hpp>
#include <omega_shadows_editor/component_editor/editors/shadow_caster_editor.hpp>
#include <omega_shadows_editor/component_editor/editors/spot_shadow_editor.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/shadows/shadow_caster.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>

namespace omega_editor
{

void register_shadows_component_editors(ComponentEditorRegistry& registry)
{
    registry.register_component<omega::DirectionalShadow>("Directional Shadow", edit_directional_shadow,
                                                          icons::draw_directional_shadow, 0, true);
    registry.register_component<omega::PointShadow>("Point Shadow", edit_point_shadow, icons::draw_point_shadow, 0,
                                                    true);
    registry.register_component<omega::SpotShadow>("Spot Shadow", edit_spot_shadow, icons::draw_spot_shadow, 0, true);
    registry.register_component<omega::ShadowCaster>("Shadow Caster", edit_shadow_caster, icons::draw_shadow_caster, 0,
                                                     true);
}

} // namespace omega_editor
