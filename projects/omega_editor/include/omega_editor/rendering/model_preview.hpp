#ifndef OMEGA_EDITOR_MODEL_PREVIEW_HPP
#define OMEGA_EDITOR_MODEL_PREVIEW_HPP

#include <omega_editor/rendering/preview_scene.hpp>

namespace omega
{

class GraphicsAssetSystem;
struct LoadedModel;

} // namespace omega

namespace omega_editor
{

struct ModelPreview
{
    std::vector<PreviewItem> items;

    omega::MeshBounds bounds;
};

std::optional<ModelPreview> build_model_preview(const omega::LoadedModel& model,
                                                const omega::GraphicsAssetSystem& assets);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODEL_PREVIEW_HPP
