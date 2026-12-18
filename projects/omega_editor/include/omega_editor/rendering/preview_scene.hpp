#ifndef OMEGA_EDITOR_PREVIEW_SCENE_HPP
#define OMEGA_EDITOR_PREVIEW_SCENE_HPP

#include <omega/graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega/graphics/assets/core/asset_id.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/mesh/mesh_handle.hpp>

#include <optional>
#include <vector>

namespace omega_editor
{

struct PreviewItem
{
    omega::MeshHandle mesh;
    // An absent material asks the pipeline to use its geometry preview material
    std::optional<omega::AssetId> material;
    omega::Matrix4 model{1.0f};
};

struct PreviewScene
{
    std::vector<PreviewItem> items;
};

bool extend_preview_bounds(omega::MeshBounds& destination, const omega::MeshBounds& source,
                           const omega::Matrix4& transform);

bool normalize_preview_scene(PreviewScene& scene, const omega::MeshBounds& bounds);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREVIEW_SCENE_HPP
