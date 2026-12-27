#include <omega_shadows_editor/component_editor/editors/shadow_editor.hpp>
#include <omega_shadows_editor/component_editor/editors/point_shadow_editor.hpp>

#include <omega_shadows/shadows/point_shadow.hpp>

namespace omega_editor
{

bool edit_point_shadow(omega::PointShadow& shadow)
{
    return edit_shadow(shadow, 128, 2048);
}

} // namespace omega_editor
