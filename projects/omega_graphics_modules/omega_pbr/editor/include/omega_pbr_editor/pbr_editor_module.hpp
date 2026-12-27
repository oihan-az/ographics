#ifndef OMEGA_PBR_EDITOR_MODULE_HPP
#define OMEGA_PBR_EDITOR_MODULE_HPP

#include <omega_editor/editor_module.hpp>

namespace omega_editor
{

EditorModule pbr_pipeline_editor_module();
EditorModule pbr_surface_editor_module();
EditorModule lights_editor_module();
EditorModule shadows_editor_module();
EditorModule atmosphere_editor_module();
EditorModule ibl_editor_module();
EditorModule tone_mapping_editor_module();
EditorModule volumetric_fog_editor_module();

} // namespace omega_editor

#endif // OMEGA_PBR_EDITOR_MODULE_HPP
