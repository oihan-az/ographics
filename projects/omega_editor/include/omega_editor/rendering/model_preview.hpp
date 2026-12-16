#ifndef OMEGA_EDITOR_MODEL_PREVIEW_HPP
#define OMEGA_EDITOR_MODEL_PREVIEW_HPP

#include <omega/graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega/graphics/render_item.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>

#include <optional>
#include <vector>

namespace omega
{

class GraphicsAssetSystem;
struct LoadedModel;

} // namespace omega

namespace omega_editor
{

struct ModelPreview
{
    std::vector<omega::RenderItem<omega::PbrOpaqueMaterial>> items;

    omega::MeshBounds bounds;
};

std::optional<ModelPreview> build_model_preview(const omega::LoadedModel& model,
                                                const omega::GraphicsAssetSystem& assets);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODEL_PREVIEW_HPP
