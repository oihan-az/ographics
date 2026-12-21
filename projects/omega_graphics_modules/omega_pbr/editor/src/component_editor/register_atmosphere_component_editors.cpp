#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_pbr_editor/component_editor/editors/atmosphere_editor.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_pbr/atmosphere/atmosphere.hpp>

namespace omega_editor
{

void register_atmosphere_component_editors(ComponentEditorRegistry& registry)
{
    registry.register_component<omega::Atmosphere>("Atmosphere", edit_atmosphere, icons::draw_atmosphere, 1, true);
}

} // namespace omega_editor
