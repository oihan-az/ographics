#ifndef OMEGA_EDITOR_PREFAB_PREVIEW_REGISTRY_HPP
#define OMEGA_EDITOR_PREFAB_PREVIEW_REGISTRY_HPP

#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega_editor/rendering/preview_scene.hpp>

#include <functional>
#include <utility>

namespace omega_editor
{

class PrefabPreviewRegistry
{
  public:
    template <typename T, typename TF> void register_component(TF extract)
    {
        m_extractors.emplace_back(
            [extract = std::move(extract)](
                const omega::ComponentSerializationRegistry& serializers, const omega::SerializedComponents& components,
                const omega::ComponentSerializationContext& context, const omega::Matrix4& world, PreviewScene& scene)
            {
                if (const auto value = serializers.decode_component<T>(components, context))
                    extract(*value, world, scene);
            });
    }

    void extract(const omega::ComponentSerializationRegistry& serializers,
                 const omega::SerializedComponents& components, const omega::ComponentSerializationContext& context,
                 const omega::Matrix4& world, PreviewScene& scene) const
    {
        for (const auto& extractor : m_extractors)
            extractor(serializers, components, context, world, scene);
    }

  private:
    using Extractor =
        std::function<void(const omega::ComponentSerializationRegistry&, const omega::SerializedComponents&,
                           const omega::ComponentSerializationContext&, const omega::Matrix4&, PreviewScene&)>;
    std::vector<Extractor> m_extractors;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREFAB_PREVIEW_REGISTRY_HPP
