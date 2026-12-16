#ifndef OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_TPP
#define OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_TPP

#include <algorithm>
#include <utility>

namespace omega_editor
{

template <typename T>
void MaterialAssetsPanel::register_material(std::string name, std::function<std::optional<ImVec4>(const T&)> preview)
{
    const std::type_index type = typeid(T);

    const auto existing =
        std::find_if(m_types.begin(), m_types.end(), [type](const MaterialType& entry) { return entry.type == type; });

    if (existing != m_types.end())
        return;

    m_types.push_back(
        {type,

         [this, name = std::move(name), preview = std::move(preview)](std::vector<widgets::AssetBrowserItem>& items,
                                                                      size_t& loaded_count, size_t& active_count)
         {
             m_materials.for_each<T>(
                 [&](omega::MaterialHandle<T> handle, const T& material)
                 {
                     const bool active = m_usage.is_active(handle);

                     const uint32_t references = m_usage.root_reference_count(handle);

                     ++loaded_count;

                     if (active)
                         ++active_count;

                     const ImVec4 color =
                         active ? ImVec4(0.40f, 0.85f, 0.50f, 1.0f) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

                     widgets::AssetBrowserItem item{};

                     item.key = widgets::asset_browser_key(handle);

                     item.name = "Material " + std::to_string(handle.index);

                     item.subtitle = name;

                     item.detail = std::to_string(references) + " root refs";

                     item.status_color = color;

                     item.visible = !m_active_only || active;

                     if (preview)
                         item.preview_color = preview(material);

                     item.cells = {{name}, {active ? "Active" : "Inactive", color}, {std::to_string(references)}};

                     items.push_back(std::move(item));
                 });
         }});
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_TPP
