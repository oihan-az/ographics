#include <omega_editor/editor_plugin.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_pbr_editor/pbr_editor_module.hpp>

#include <imgui.h>

namespace
{

void bind_ui(const omega_editor::PluginUiContext& ui)
{
    ImGui::SetAllocatorFunctions(ui.allocate, ui.release, ui.user);
    ImGui::SetCurrentContext(ui.imgui);
    omega_editor::fonts::set_fonts(ui.regular, ui.medium, ui.semibold);
}

} // namespace

extern "C" OMEGA_EDITOR_PLUGIN_EXPORT bool omega_query_editor_plugin(uint32_t abi, omega_editor::EditorModule* module)
{
    if (abi != omega_editor::editor_plugin_abi || !module)
        return false;

    *module = omega_editor::pbr_editor_module();
    module->bind_ui = bind_ui;
    return true;
}
