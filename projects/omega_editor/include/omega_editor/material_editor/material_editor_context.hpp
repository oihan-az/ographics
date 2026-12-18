#ifndef OMEGA_EDITOR_MATERIAL_EDITOR_CONTEXT_HPP
#define OMEGA_EDITOR_MATERIAL_EDITOR_CONTEXT_HPP

#include <omega_graphics/texture/texture_handle.hpp>
#include <omega_editor/widgets/asset_browser.hpp>

#include <functional>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class MaterialEditorRegistry;

struct MaterialEditorContext
{
    const omega::GraphicsAssetSystem& assets;
    const MaterialEditorRegistry& editors;

    std::function<void(const widgets::AssetBrowserKey&)> select_material;

    std::function<std::optional<ImTextureID>(omega::TextureHandle)> texture_thumbnail;

    std::function<void(omega::TextureHandle)> select_texture;

    std::function<std::optional<ImTextureID>(const widgets::AssetBrowserKey&)> material_thumbnail;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_EDITOR_CONTEXT_HPP
