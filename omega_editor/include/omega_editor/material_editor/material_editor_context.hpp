#ifndef OMEGA_EDITOR_MATERIAL_EDITOR_CONTEXT_HPP
#define OMEGA_EDITOR_MATERIAL_EDITOR_CONTEXT_HPP

#include <omega_editor/widgets/asset_browser.hpp>

#include <functional>

namespace omega
{

class MaterialSystem;

} // namespace omega

namespace omega_editor
{

class MaterialEditorRegistry;

struct MaterialEditorContext
{
    const omega::MaterialSystem& materials;
    const MaterialEditorRegistry& editors;

    std::function<void(const widgets::AssetBrowserKey&)> select_material;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_EDITOR_CONTEXT_HPP