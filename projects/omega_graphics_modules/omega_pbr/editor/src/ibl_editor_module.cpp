#include <omega_pbr_editor/pbr_editor_module.hpp>
#include <omega_pbr/ibl/ibl.hpp>

namespace omega_editor
{

EditorModule ibl_editor_module()
{
    return {.runtime = {omega::IblBuilder::id, omega::register_ibl_runtime}, .display_name = "Image-Based Lighting"};
}

} // namespace omega_editor
