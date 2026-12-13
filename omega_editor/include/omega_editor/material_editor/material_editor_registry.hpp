#ifndef OMEGA_EDITOR_MATERIAL_EDITOR_REGISTRY_HPP
#define OMEGA_EDITOR_MATERIAL_EDITOR_REGISTRY_HPP

#include <omega_editor/material_editor/material_editor.hpp>
#include <omega/material/material_handle.hpp>

#include <vector>

namespace omega_editor
{

struct MaterialDragPayload
{
    uint32_t type_index;
    uint32_t index;
    uint32_t generation;
};

class MaterialEditorRegistry
{
  public:
    template <typename T>
    void register_material(std::string name, std::function<bool(T&, MaterialEditorContext&)> edit,
                           std::function<std::optional<MaterialPreview>(const T&, const omega::GraphicsAssetSystem&)> preview = {});

    const MaterialEditor* find(const widgets::AssetBrowserKey& key) const;

    const std::vector<MaterialEditor>& editors() const;

    void begin_drag(const widgets::AssetBrowserKey& key) const;

    template <typename T>
    std::optional<omega::MaterialHandle<T>> accept_drop(const omega::GraphicsAssetSystem& materials) const;

  private:
    std::vector<MaterialEditor> m_editors;
};

} // namespace omega_editor

#include <omega_editor/material_editor/material_editor_registry.tpp>

#endif // OMEGA_EDITOR_MATERIAL_EDITOR_REGISTRY_HPP