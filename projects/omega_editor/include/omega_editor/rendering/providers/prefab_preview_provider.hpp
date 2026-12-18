#ifndef OMEGA_EDITOR_PREFAB_PREVIEW_PROVIDER_HPP
#define OMEGA_EDITOR_PREFAB_PREVIEW_PROVIDER_HPP

namespace omega
{
class PrefabSystem;
class GraphicsAssetSystem;
class ComponentSerializationRegistry;
} // namespace omega

namespace omega_editor
{
class RenderedThumbnailCache;
class PrefabPreviewRegistry;

void register_prefab_preview_provider(RenderedThumbnailCache& cache, const omega::PrefabSystem& prefabs,
                                      const omega::GraphicsAssetSystem& assets,
                                      const omega::ComponentSerializationRegistry& serializers,
                                      PrefabPreviewRegistry registry);
} // namespace omega_editor

#endif // OMEGA_EDITOR_PREFAB_PREVIEW_PROVIDER_HPP
