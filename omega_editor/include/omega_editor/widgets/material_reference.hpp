#ifndef OMEGA_EDITOR_MATERIAL_REFERENCE_HPP
#define OMEGA_EDITOR_MATERIAL_REFERENCE_HPP

#include <omega_editor/widgets/asset_reference.hpp>

#include <omega_editor/material_editor/material_editor_context.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>

#include <string>

namespace omega_editor::widgets
{

template <typename T>
bool edit_material_reference(const char* label, omega::MaterialHandle<T>& handle, MaterialEditorContext& ctx)
{
    const auto key = asset_browser_key(handle);

    const MaterialEditor* editor = ctx.editors.find(key);

    AssetReferencePresentation presentation{};

    presentation.name = "None";
    presentation.show_preview = true;

    if (ctx.materials.has(handle))
    {
        presentation.name = "Material " + std::to_string(handle.index);

        if (editor)
            presentation.detail = editor->name;

        // Prefer a rendered material thumbnail
        if (ctx.material_thumbnail)
            presentation.preview = ctx.material_thumbnail(key);

        // Fall back to the registered material preview
        if (!presentation.preview && editor && editor->preview)
        {
            if (const auto preview = editor->preview(key, ctx.materials))
            {
                presentation.preview_color = preview->color;

                if (preview->texture.is_valid() && ctx.texture_thumbnail)
                    presentation.preview = ctx.texture_thumbnail(preview->texture);
            }
        }
    }
    else if (handle.is_valid())
    {
        presentation.name = "Missing material";
    }

    return edit_asset_reference(
        label, handle, presentation,

        [&ctx]()
        {
            return ctx.editors.accept_drop<T>(ctx.materials);
        },

        [&ctx](omega::MaterialHandle<T> selected)
        {
            if (ctx.materials.has(selected) && ctx.select_material)
                ctx.select_material(asset_browser_key(selected));
        },

        false);
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_MATERIAL_REFERENCE_HPP