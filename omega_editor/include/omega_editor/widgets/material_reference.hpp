#ifndef OMEGA_EDITOR_MATERIAL_REFERENCE_HPP
#define OMEGA_EDITOR_MATERIAL_REFERENCE_HPP

#include <omega_editor/material_editor/material_editor_context.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>

#include <string>

namespace omega_editor::widgets
{

template <typename T>
bool edit_material_reference(const char* label, omega::MaterialHandle<T>& handle, MaterialEditorContext& ctx)
{
    ImGui::PushID(label);

    ImGui::TextDisabled("%s", label);

    const bool valid = ctx.materials.has(handle);
    const auto key = asset_browser_key(handle);

    const MaterialEditor* editor = ctx.editors.find(key);

    std::string name = "None";

    if (valid)
    {
        name = editor ? editor->name : "Material";
        name += " " + std::to_string(handle.index);
    }

    name += "###MaterialReference";

    const bool clicked = ImGui::Button(name.c_str(), ImVec2(-1.0f, ImGui::GetFrameHeight() * 1.5f));

    bool changed = false;

    // Accept only compatible material types.
    if (const auto dropped = ctx.editors.accept_drop<T>(ctx.materials))
    {
        if (handle != *dropped)
        {
            handle = *dropped;
            changed = true;
        }
    }

    // Navigate to the referenced material.
    if (!changed && clicked && valid && ctx.select_material)
        ctx.select_material(key);

    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Click to inspect or drop a compatible material here.");

    ImGui::PopID();

    return changed;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_MATERIAL_REFERENCE_HPP