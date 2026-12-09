#ifndef OMEGA_EDITOR_MATERIAL_EDITOR_HPP
#define OMEGA_EDITOR_MATERIAL_EDITOR_HPP

#include <omega_editor/widgets/asset_browser.hpp>
#include <omega/texture/texture_handle.hpp>

#include <functional>
#include <optional>
#include <string>
#include <typeindex>

namespace omega
{

class MaterialSystem;
class MaterialUsageSystem;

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

    bool active = false;
    uint32_t root_references = 0;

    std::optional<MaterialPreview> preview;
};

using MaterialAssetVisitor = std::function<void(const MaterialAssetInfo&)>;

struct MaterialEditor
{
    std::type_index type = typeid(void);
    std::string name;

    std::function<void(const omega::MaterialSystem&, const omega::MaterialUsageSystem&, const MaterialAssetVisitor&)> enumerate;
    std::function<bool(const widgets::AssetBrowserKey&, const omega::MaterialSystem&)> has;
    std::function<bool(const widgets::AssetBrowserKey&, omega::MaterialSystem&, MaterialEditorContext&)> edit;
    std::function<std::optional<MaterialPreview>(const widgets::AssetBrowserKey&, const omega::MaterialSystem&)> preview;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_EDITOR_HPP