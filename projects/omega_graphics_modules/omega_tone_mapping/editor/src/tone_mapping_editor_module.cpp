#include <omega_tone_mapping_editor/editor_module.hpp>
#include <omega_tone_mapping/runtime.hpp>

namespace omega_editor
{

EditorModule tone_mapping_editor_module()
{
    return {.runtime = {"omega.tone_mapping", omega::register_tone_mapping_runtime}, .display_name = "Tone Mapping"};
}

} // namespace omega_editor
