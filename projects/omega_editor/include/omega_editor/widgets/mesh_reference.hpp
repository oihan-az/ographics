#ifndef OMEGA_EDITOR_MESH_REFERENCE_HPP
#define OMEGA_EDITOR_MESH_REFERENCE_HPP

#include <omega_editor/mesh_editor/mesh_editor_context.hpp>
#include <omega_editor/widgets/asset_reference.hpp>
#include <omega_editor/widgets/mesh_drag_drop.hpp>

#include <string>

namespace omega_editor::widgets
{

inline bool edit_mesh_reference(const char* label, omega::MeshHandle& handle, MeshEditorContext& ctx,
                                const ogfx::VertexInputStateDesc* required_layout = nullptr)
{
    const auto* info = ctx.assets.inspect(handle);
    const auto* mesh = ctx.assets.metadata(handle);

    AssetReferencePresentation presentation{};

    presentation.name = "None";
    presentation.show_preview = true;

    if (info && mesh)
    {
        presentation.name = info->options.name.empty() ? "Mesh " + std::to_string(handle.index) : info->options.name;

        presentation.detail =
            std::to_string(mesh->vertex_count) + " vertices | " + std::to_string(mesh->index_count) + " indices";

        if (required_layout && !omega::same_layout(mesh->vertex_input, *required_layout))
        {
            presentation.detail = "Incompatible vertex layout";
        }

        if (ctx.mesh_thumbnail)
            presentation.preview = ctx.mesh_thumbnail(handle);
    }
    else if (handle.is_valid())
    {
        presentation.name = "Missing mesh";
    }

    return edit_asset_reference(
        label, handle, presentation,

        [&ctx, required_layout]() { return accept_mesh_drop(ctx.assets, required_layout); },

        [&ctx](omega::MeshHandle selected)
        {
            if (ctx.assets.inspect(selected) && ctx.select_mesh)
                ctx.select_mesh(selected);
        },

        true);
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_MESH_REFERENCE_HPP
