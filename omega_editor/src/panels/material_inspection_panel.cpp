#include <omega_editor/panels/material_assets_panel.hpp>
#include <omega_editor/panels/material_inspection_panel.hpp>

#include <omega_editor/material_editor/material_editor_registry.hpp>
#include <omega_editor/material_editor/material_editor_context.hpp>

#include <imgui.h>

namespace omega_editor
{

MaterialInspectionPanel::MaterialInspectionPanel(omega::MaterialSystem& materials, omega::TextureSystem& textures,
                                                const MaterialEditorRegistry& editors,
                                                MaterialAssetsPanel& assets)
    : m_materials(materials), m_textures(textures), m_editors(editors), m_assets(assets)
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

    // Material preview
    if (const auto thumbnail = m_assets.get_thumbnail(*selected, true))
    {
        ImGui::Spacing();

        const float available_width = ImGui::GetContentRegionAvail().x;
        const float preview_size = std::min(available_width, 256.0f);

        if (preview_size > 0.0f)
        {
            const float offset = (available_width - preview_size) * 0.5f;

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);

            ImGui::Image(*thumbnail, ImVec2(preview_size, preview_size));
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    std::optional<widgets::AssetBrowserKey> material_navigation;
    std::optional<omega::TextureHandle> texture_navigation;

    MaterialEditorContext ctx{m_materials,
                              m_editors,

                              [&](const widgets::AssetBrowserKey& key) { material_navigation = key; },

                              m_textures,
                              m_texture_thumbnail,

                              [&](omega::TextureHandle handle) { texture_navigation = handle; }};

    ctx.material_thumbnail = [this](const widgets::AssetBrowserKey& key) { return m_assets.get_thumbnail(key, true); };

    editor->edit(*selected, m_materials, ctx);

    if (material_navigation)
        m_assets.select(*material_navigation);

    if (texture_navigation && m_select_texture)
        m_select_texture(*texture_navigation);

    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();
}

void MaterialInspectionPanel::set_texture_callbacks(
    std::function<std::optional<ImTextureID>(omega::TextureHandle)> thumbnail,
    std::function<void(omega::TextureHandle)> select)
{
    m_texture_thumbnail = std::move(thumbnail);
    m_select_texture = std::move(select);
}

} // namespace omega_editor