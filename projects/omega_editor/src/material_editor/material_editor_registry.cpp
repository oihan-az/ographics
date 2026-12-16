#include <omega_editor/material_editor/material_editor_registry.hpp>

namespace omega_editor
{

const MaterialEditor* MaterialEditorRegistry::find(const widgets::AssetBrowserKey& key) const
{
    for (const MaterialEditor& editor : m_editors)
    {
        if (editor.type == key.type)
            return &editor;
    }

    return nullptr;
}

const std::vector<MaterialEditor>& MaterialEditorRegistry::editors() const
{
    return m_editors;
}

void MaterialEditorRegistry::begin_drag(const widgets::AssetBrowserKey& key) const
{
    const MaterialEditor* editor = find(key);
    if (!editor)
        return;

    if (!ImGui::BeginDragDropSource())
        return;

    const MaterialDragPayload payload{static_cast<uint32_t>(editor - m_editors.data()), key.index, key.generation};

    ImGui::SetDragDropPayload("OMEGA_MATERIAL", &payload, sizeof(payload));

    ImGui::Text("%s %u", editor->name.c_str(), key.index);

    ImGui::EndDragDropSource();
}

} // namespace omega_editor
