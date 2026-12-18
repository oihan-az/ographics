#ifndef OMEGA_EDITOR_REGISTER_PREVIEW_PROVIDERS_HPP
#define OMEGA_EDITOR_REGISTER_PREVIEW_PROVIDERS_HPP

namespace omega
{
class GraphicsSystem;
class ModelSystem;
class PrefabSystem;
class ComponentSerializationRegistry;
} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;

void register_preview_providers(RenderedThumbnailCache& cache, omega::GraphicsSystem& graphics,
                                const omega::ModelSystem& models, const omega::PrefabSystem& prefabs,
                                const omega::ComponentSerializationRegistry& serializers);

} // namespace omega_editor

#endif // OMEGA_EDITOR_REGISTER_PREVIEW_PROVIDERS_HPP
