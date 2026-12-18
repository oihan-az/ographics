#ifndef OMEGA_EDITOR_PBR_OPAQUE_PREVIEW_PROVIDER_HPP
#define OMEGA_EDITOR_PBR_OPAQUE_PREVIEW_PROVIDER_HPP

#include <omega_graphics/mesh/mesh_handle.hpp>

namespace omega_editor
{

class RenderedThumbnailCache;

void register_pbr_opaque_preview_provider(RenderedThumbnailCache& cache, omega::MeshHandle sphere);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PBR_OPAQUE_PREVIEW_PROVIDER_HPP
