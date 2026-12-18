#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/component_editor/register_component_editors.hpp>

#include <omega_editor/component_editor/editors/atmosphere_editor.hpp>
#include <omega_editor/component_editor/editors/directional_light_editor.hpp>
#include <omega_editor/component_editor/editors/directional_shadow_editor.hpp>
#include <omega_editor/component_editor/editors/orthogonal_camera_editor.hpp>
#include <omega_editor/component_editor/editors/perspective_camera_editor.hpp>
#include <omega_editor/component_editor/editors/point_light_editor.hpp>
#include <omega_editor/component_editor/editors/point_shadow_editor.hpp>
#include <omega_editor/component_editor/editors/shadow_caster_editor.hpp>
#include <omega_editor/component_editor/editors/spot_light_editor.hpp>
#include <omega_editor/component_editor/editors/spot_shadow_editor.hpp>
#include <omega_editor/component_editor/editors/transform_editor.hpp>
#include <omega_editor/component_editor/editors/pbr_opaque_renderable_editor.hpp>

#include <omega_editor/icons/icons.hpp>

#include <omega_pbr/atmosphere/atmosphere.hpp>
#include <omega_graphics/camera/camera.hpp>
#include <omega_pbr/lighting/directional_light.hpp>
#include <omega_pbr/lighting/point_light.hpp>
#include <omega_pbr/lighting/spot_light.hpp>
#include <omega_pbr/shadows/directional_shadow.hpp>
#include <omega_pbr/shadows/point_shadow.hpp>
#include <omega_pbr/shadows/shadow_caster.hpp>
#include <omega_pbr/shadows/spot_shadow.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_pbr/renderable/pbr_opaque_renderable.hpp>

namespace omega_editor
{

void register_component_editors(ComponentEditorRegistry& registry)
{
    registry.register_component<omega::Transform>("Transform", edit_transform, icons::draw_transform);

    registry.register_component<omega::PerspectiveCamera>("Perspective Camera", edit_perspective_camera,
                                                          icons::draw_perspective_camera, 3);
    registry.register_component<omega::OrthogonalCamera>("Orthographic Camera", edit_orthogonal_camera,
                                                         icons::draw_orthographic_camera, 3);

    registry.register_component<omega::DirectionalLight>("Directional Light", edit_directional_light,
                                                         icons::draw_directional_light, 2);
    registry.register_component<omega::PointLight>("Point Light", edit_point_light, icons::draw_point_light, 2);
    registry.register_component<omega::SpotLight>("Spot Light", edit_spot_light, icons::draw_spot_light, 2);

    registry.register_component<omega::Atmosphere>("Atmosphere", edit_atmosphere, icons::draw_atmosphere, 1);

    registry.register_component<omega::DirectionalShadow>("Directional Shadow", edit_directional_shadow,
                                                          icons::draw_directional_shadow);
    registry.register_component<omega::PointShadow>("Point Shadow", edit_point_shadow, icons::draw_point_shadow);
    registry.register_component<omega::SpotShadow>("Spot Shadow", edit_spot_shadow, icons::draw_spot_shadow);

    registry.register_component<omega::PbrOpaqueRenderable>("PBR Opaque Renderable", edit_pbr_opaque_renderable,
                                                            icons::draw_pbr_opaque_renderable, 1);

    registry.register_component<omega::ShadowCaster>("Shadow Caster", edit_shadow_caster, icons::draw_shadow_caster);
}

} // namespace omega_editor
