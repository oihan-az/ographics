#include <omega_editor/panels/material_assets_panel.hpp>
#include <omega_editor/panels/material_inspection_panel.hpp>

#include <omega_editor/material_editor/material_editor_registry.hpp>
#include <omega_editor/material_editor/material_editor_context.hpp>

#include <imgui.h>

namespace omega_editor
{

MaterialInspectionPanel::MaterialInspectionPanel(omega::MaterialSystem& materials,
                                                 const MaterialEditorRegistry& editors,
                                                 MaterialAssetsPanel& assets)
    : m_materials(materials), m_editors(editors), m_assets(assets)
{
}

const char* MaterialInspectionPanel::title() const
{
    return "Material Inspector";
}

void MaterialInspectionPanel::render()
{
    const auto selected = m_assets.selected();

    if (!selected)
    {
        ImGui::TextDisabled("No material selected.");
        return;
    }

    const MaterialEditor* editor = m_editors.find(*selected);

    if (!editor || !editor->has(*selected, m_materials))
    {
        ImGui::TextDisabled("Material no longer available.");
        return;
    }

    ImGui::PushID(selected->type.name());
    ImGui::PushID(static_cast<int>(selected->index));
    ImGui::PushID(static_cast<int>(selected->generation));

    ImGui::Text("Material %u", selected->index);
    ImGui::TextDisabled("%s", editor->name.c_str());

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    std::optional<widgets::AssetBrowserKey> navigation_target;

    MaterialEditorContext ctx{m_materials, m_editors,
                              [&](const widgets::AssetBrowserKey& key) { navigation_target = key; }};

    editor->edit(*selected, m_materials, ctx);

    if (navigation_target)
        m_assets.select(*navigation_target);

    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();
}

} // namespace omega_editor