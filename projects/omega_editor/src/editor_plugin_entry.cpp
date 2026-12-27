#include <omega_editor/editor_plugin.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/editor_module.hpp>

namespace omega_editor
{
EditorModule OMEGA_PLUGIN_FACTORY();
} // namespace omega_editor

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

extern "C" OMEGA_EDITOR_PLUGIN_EXPORT bool omega_get_editor_module(omega_editor::EditorModule* module)
{
    if (!module)
        return false;

    *module = omega_editor::OMEGA_PLUGIN_FACTORY();
    module->bind_ui = bind_ui;
    return true;
}
