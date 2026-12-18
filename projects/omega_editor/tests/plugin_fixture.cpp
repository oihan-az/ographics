#include <omega_editor/editor_plugin.hpp>

namespace
{

void register_types(omega::ComponentSerializationRegistry&, omega::AssetSerializationRegistry&, omega::GraphicsSystem&)
{
}

} // namespace

extern "C" OMEGA_EDITOR_PLUGIN_EXPORT bool omega_query_editor_plugin(uint32_t abi, omega_editor::EditorModule* module)
{
    if (abi != omega_editor::editor_plugin_abi || !module)
        return false;

    *module = {.runtime = {"fixture.discovered", register_types}};
    return true;
}
