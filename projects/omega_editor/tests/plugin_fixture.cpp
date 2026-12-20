#include <omega_editor/editor_plugin.hpp>

namespace
{

void register_types(omega::ComponentSerializationRegistry&, omega::AssetSerializationRegistry&, omega::GraphicsSystem&)
{
}

} // namespace

extern "C" OMEGA_EDITOR_PLUGIN_EXPORT bool omega_get_editor_module(omega_editor::EditorModule* module)
{
    if (!module)
        return false;

    *module = {.runtime = {"fixture.discovered", register_types}};
    return true;
}
