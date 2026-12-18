#ifndef OMEGA_EDITOR_MODEL_PREVIEW_HPP
#define OMEGA_EDITOR_MODEL_PREVIEW_HPP

#include <omega/graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega/graphics/assets/core/asset_id.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/mesh/mesh_handle.hpp>

#include <optional>
#include <vector>

namespace omega
{

class GraphicsAssetSystem;
struct LoadedModel;

} // namespace omega

namespace omega_editor
{

struct ModelPreviewItem
{
    omega::MeshHandle mesh;
    omega::AssetId material;
    omega::Matrix4 model;
};

struct ModelPreview
{
    std::vector<ModelPreviewItem> items;

    omega::MeshBounds bounds;
};

std::optional<ModelPreview> build_model_preview(const omega::LoadedModel& model,
                                                const omega::GraphicsAssetSystem& assets);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODEL_PREVIEW_HPP
