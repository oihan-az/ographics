#ifndef OMEGA_EDITOR_MODEL_PREVIEW_PROVIDER_HPP
#define OMEGA_EDITOR_MODEL_PREVIEW_PROVIDER_HPP

namespace omega
{
class ModelSystem;
class GraphicsAssetSystem;
} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;

void register_model_preview_provider(RenderedThumbnailCache& cache, const omega::ModelSystem& models,
                                     const omega::GraphicsAssetSystem& assets);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODEL_PREVIEW_PROVIDER_HPP
