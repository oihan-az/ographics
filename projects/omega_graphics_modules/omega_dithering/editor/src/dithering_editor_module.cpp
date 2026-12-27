#include <omega_dithering_editor/editor_module.hpp>
#include <omega_dithering/runtime.hpp>

namespace omega_editor
{

EditorModule dithering_editor_module()
{
    return {.runtime = {"omega.dithering", omega::register_dithering_runtime}, .display_name = "Dithering"};
}

} // namespace omega_editor
