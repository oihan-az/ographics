#include <omega_pbr_editor/pbr_editor_module.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>

namespace omega_editor
{

EditorModule tone_mapping_editor_module()
{
    return {.runtime = {"omega.tone_mapping", omega::register_tone_mapping_runtime}, .display_name = "Tone Mapping"};
}

} // namespace omega_editor
