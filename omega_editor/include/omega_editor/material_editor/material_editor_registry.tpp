#ifndef OMEGA_EDITOR_MATERIAL_EDITOR_REGISTRY_TPP
#define OMEGA_EDITOR_MATERIAL_EDITOR_REGISTRY_TPP

#include <omega/material/material_system.hpp>
#include <omega/material/material_usage_system.hpp>

#include <algorithm>
#include <utility>
#include <cstring>

namespace omega_editor
{

template <typename T>
void MaterialEditorRegistry::register_material(
    std::string name, std::function<bool(T&, MaterialEditorContext&)> edit,
    std::function<std::optional<MaterialPreview>(const T&, const omega::MaterialSystem&)> preview)
{
    using Handle = omega::MaterialHandle<T>;
    const std::type_index type = typeid(Handle);

    const auto existing = std::find_if(m_editors.begin(), m_editors.end(), [type](const MaterialEditor& editor) { return editor.type == type; });
    if (existing != m_editors.end())
        return;

    MaterialEditor editor{};

    editor.type = type;
    editor.name = std::move(name);

    editor.preview = [preview](const widgets::AssetBrowserKey& key,
                               const omega::MaterialSystem& materials) -> std::optional<MaterialPreview>
    {
        if (key.type != typeid(Handle) || !preview)
            return std::nullopt;

        const T* material = materials.get(Handle{key.index, key.generation});
        if (!material)
            return std::nullopt;

        return preview(*material, materials);
    };

    // Enumerate all materials of this type
    editor.enumerate = [preview = std::move(preview)](const omega::MaterialSystem& materials,
                                                      const omega::MaterialUsageSystem& usage,
                                                      const MaterialAssetVisitor& visitor)
    {
        materials.for_each<T>(
            [&](Handle handle, const T& material)
            {
                MaterialAssetInfo info{};

                info.key = widgets::asset_browser_key(handle);
                info.active = usage.is_active(handle);
                info.root_references = usage.root_reference_count(handle);

                if (preview)
                    info.preview = preview(material, materials);

                visitor(info);
            });
    };

    // Validate a type-erased material handle
    editor.has = [](const widgets::AssetBrowserKey& key, const omega::MaterialSystem& materials)
    {
        if (key.type != typeid(Handle))
            return false;

        return materials.has(Handle{key.index, key.generation});
    };

    // Recover the typed material and invoke its editor
    editor.edit = [edit = std::move(edit)](const widgets::AssetBrowserKey& key, omega::MaterialSystem& materials, MaterialEditorContext& ctx)
    {
        if (key.type != typeid(Handle) || !edit)
            return false;

        const Handle handle{key.index, key.generation};

        T* material = materials.get(handle);
        if (!material)
            return false;

        if (!edit(*material, ctx))
            return false;

        return materials.mark_dirty(handle);
    };

    m_editors.push_back(std::move(editor));
}

template <typename T>
std::optional<omega::MaterialHandle<T>> MaterialEditorRegistry::accept_drop(const omega::MaterialSystem& materials) const
{
    using Handle = omega::MaterialHandle<T>;

    if (!ImGui::BeginDragDropTarget())
        return std::nullopt;

    std::optional<Handle> result;

    // Check compatibility before accepting or highlighting the target
    const ImGuiPayload* payload = ImGui::GetDragDropPayload();
    if (payload && payload->IsDataType("OMEGA_MATERIAL") && payload->DataSize == sizeof(MaterialDragPayload))
    {
        MaterialDragPayload data{};

        std::memcpy(&data, payload->Data, sizeof(data));

        if (data.type_index < m_editors.size() && m_editors[data.type_index].type == typeid(Handle))
        {
            const Handle handle{data.index, data.generation};
            if (materials.has(handle))
            {
                const ImGuiPayload* accepted = ImGui::AcceptDragDropPayload("OMEGA_MATERIAL");

                if (accepted && accepted->IsDelivery())
                    result = handle;
            }
        }
    }

    ImGui::EndDragDropTarget();

    return result;
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_EDITOR_REGISTRY_TPP