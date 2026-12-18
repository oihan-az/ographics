#include <omega_editor/rendering/providers/model_preview_provider.hpp>
#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/rendering/model_preview.hpp>

#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/model/model_system.hpp>

#include <utility>

namespace omega_editor
{

void register_model_preview_provider(RenderedThumbnailCache& cache, const omega::ModelSystem& models,
                                     const omega::GraphicsAssetSystem& assets)
{
    cache.register_type(
        typeid(omega::ModelHandle),
        [&models, &assets](const RenderedThumbnailCache::Key& key) -> std::optional<PreviewScene>
        {
            const auto* model = models.get({key.index, key.generation});
            if (!model)
                return std::nullopt;

            auto preview = build_model_preview(*model, assets);
            if (!preview)
                return std::nullopt;

            PreviewScene scene{std::move(preview->items)};
            if (!normalize_preview_scene(scene, preview->bounds))
                return std::nullopt;

            return scene;
        },
        [&models](const RenderedThumbnailCache::Key& key) { return models.is_valid({key.index, key.generation}); },
        [&models, &assets](const RenderedThumbnailCache::Key& key) -> uint64_t
        {
            const auto* model = models.get({key.index, key.generation});
            if (!model)
                return 0;

            uint64_t revision = 1;

            const auto combine = [&](omega::AssetId id)
            {
                const uint64_t value = assets.dependency_revision(id);
                revision ^=
                    value + omega::AssetIdHash{}(id) + 0x9e3779b97f4a7c15ull + (revision << 6) + (revision >> 2);
            };

            for (const auto& mesh : model->meshes)
            {
                for (const auto& primitive : mesh.primitives)
                {
                    combine(omega::AssetId::from(primitive.mesh));
                    combine(primitive.material);
                }
            }

            return revision;
        });
}

} // namespace omega_editor
