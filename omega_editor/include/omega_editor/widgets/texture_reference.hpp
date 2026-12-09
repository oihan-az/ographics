#ifndef OMEGA_EDITOR_TEXTURE_REFERENCE_HPP
#define OMEGA_EDITOR_TEXTURE_REFERENCE_HPP

#include <omega_editor/widgets/asset_reference.hpp>
#include <omega_editor/widgets/texture_drag_drop.hpp>

#include <omega_editor/material_editor/material_editor_context.hpp>

namespace omega_editor::widgets
{

inline bool edit_texture_reference(const char* label, omega::TextureHandle& handle, MaterialEditorContext& ctx)
{
    const auto* texture = ctx.textures.get(handle);

    AssetReferencePresentation presentation{};

    presentation.name = "None";
    presentation.show_preview = true;

    if (texture)
    {
        const auto& asset = texture->asset;

        presentation.name = "Texture " + std::to_string(handle.index);
        presentation.detail = std::to_string(asset.width) + " x " + std::to_string(asset.height);
        presentation.preview_aspect = static_cast<float>(asset.width) / static_cast<float>(std::max(1u, asset.height));

        if (ctx.texture_thumbnail)
            presentation.preview = ctx.texture_thumbnail(handle);
    }
    else if (handle.is_valid())
    {
        presentation.name = "Missing texture";
    }

    return edit_asset_reference(
        label, handle, presentation,

        [&ctx]() { return accept_texture_drop(ctx.textures); },

        [&ctx](omega::TextureHandle selected)
        {
            if (ctx.textures.get(selected) && ctx.select_texture)
                ctx.select_texture(selected);
        },

        true);
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_TEXTURE_REFERENCE_HPP