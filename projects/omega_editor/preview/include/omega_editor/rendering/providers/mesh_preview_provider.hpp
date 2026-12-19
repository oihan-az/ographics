#ifndef OMEGA_EDITOR_MESH_PREVIEW_PROVIDER_HPP
#define OMEGA_EDITOR_MESH_PREVIEW_PROVIDER_HPP

namespace omega
{
class GraphicsAssetSystem;
} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;

void register_mesh_preview_provider(RenderedThumbnailCache& cache, const omega::GraphicsAssetSystem& assets);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MESH_PREVIEW_PROVIDER_HPP
