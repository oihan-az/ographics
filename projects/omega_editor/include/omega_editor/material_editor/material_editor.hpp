#ifndef OMEGA_EDITOR_MATERIAL_EDITOR_HPP
#define OMEGA_EDITOR_MATERIAL_EDITOR_HPP

#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_graphics/texture/texture_handle.hpp>

#include <functional>
#include <optional>
#include <string>
#include <typeindex>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

struct MaterialEditorContext;

struct MaterialPreview
{
    ImVec4 color{1.0f, 1.0f, 1.0f, 1.0f};
    omega::TextureHandle texture;
};

struct MaterialAssetInfo
{
    widgets::AssetBrowserKey key;

    bool referenced = false;
    uint32_t references = 0;

    std::optional<MaterialPreview> preview;
};

using MaterialAssetVisitor = std::function<void(const MaterialAssetInfo&)>;

struct MaterialEditor
{
    std::type_index type = typeid(void);
    std::string name;

    std::function<void(const omega::GraphicsAssetSystem&, const MaterialAssetVisitor&)> enumerate;
    std::function<bool(const widgets::AssetBrowserKey&, const omega::GraphicsAssetSystem&)> has;
    std::function<bool(const widgets::AssetBrowserKey&, omega::GraphicsAssetSystem&, MaterialEditorContext&,
                       std::function<bool(bool)>&)>
        edit;
    std::function<std::optional<MaterialPreview>(const widgets::AssetBrowserKey&, const omega::GraphicsAssetSystem&)>
        preview;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_EDITOR_HPP
