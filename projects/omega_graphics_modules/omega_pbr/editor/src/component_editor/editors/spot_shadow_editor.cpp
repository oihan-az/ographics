#include <omega_pbr_editor/component_editor/editors/shadow_editor.hpp>
#include <omega_pbr_editor/component_editor/editors/spot_shadow_editor.hpp>

#include <omega_pbr/shadows/spot_shadow.hpp>

namespace omega_editor
{

bool edit_spot_shadow(omega::SpotShadow& shadow)
{
    return edit_shadow(shadow, 128, 1024);
}

} // namespace omega_editor
