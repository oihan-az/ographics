#include <omega_editor/rendering/providers/prefab_preview_provider.hpp>
#include <omega_editor/rendering/prefab_preview_registry.hpp>
#include <omega_editor/assets/rendered_thumbnail_cache.hpp>

#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_scene/transform/matrix_transform.hpp>

#include <exception>
#include <limits>
#include <map>
#include <utility>

namespace omega_editor
{

namespace
{

std::optional<PreviewScene> build_preview(const omega::PrefabAsset& prefab, const omega::GraphicsAssetSystem& assets,
                                          const omega::ComponentSerializationRegistry& serializers,
                                          const PrefabPreviewRegistry& registry)
{
    omega::ComponentSerializationContext context;
    context.read_asset = [&prefab](const auto& id)
    {
        return prefab.references.at(id);
    };

    // Walk the serialized hierarchy without creating temporary ECS entities
    using Entry = omega::EntityHierarchyEntry;
    std::map<std::string, std::vector<const Entry*>> children;
    std::vector<std::pair<const Entry*, omega::Matrix4>> pending;
    for (const auto& entity : prefab.hierarchy.entities)
    {
        if (entity.parent)
            children[*entity.parent].push_back(&entity);
        else
            pending.emplace_back(&entity, omega::Matrix4{1.0f});
    }

    PreviewScene scene;
    size_t visited = 0;
    while (!pending.empty())
    {
        const auto [entity, parent] = pending.back();
        pending.pop_back();
        if (++visited > prefab.hierarchy.entities.size())
            return std::nullopt;

        auto world = parent;
        if (const auto transform = serializers.decode_component<omega::Transform>(entity->components, context))
            world = parent * omega::mtx_transform(*transform);

        registry.extract(serializers, entity->components, context, world, scene);

        if (const auto it = children.find(entity->id); it != children.end())
            for (const auto* child : it->second)
                pending.emplace_back(child, world);
    }

    if (visited != prefab.hierarchy.entities.size() || scene.items.empty())
        return std::nullopt;

    omega::MeshBounds bounds;
    bounds.minimum.fill(std::numeric_limits<float>::max());
    bounds.maximum.fill(std::numeric_limits<float>::lowest());
    for (const auto& item : scene.items)
    {
        const auto* metadata = assets.metadata(item.mesh);
        if (!metadata || !metadata->bounds || !metadata->vertex_count ||
            (item.material && !assets.inspect(*item.material)) ||
            !extend_preview_bounds(bounds, *metadata->bounds, item.model))
            return std::nullopt;
    }

    if (!normalize_preview_scene(scene, bounds))
        return std::nullopt;

    return scene;
}

} // namespace

void register_prefab_preview_provider(RenderedThumbnailCache& cache, const omega::PrefabSystem& prefabs,
                                      const omega::GraphicsAssetSystem& assets,
                                      const omega::ComponentSerializationRegistry& serializers,
                                      PrefabPreviewRegistry registry)
{
    cache.register_type(
        typeid(omega::PrefabHandle),
        [&prefabs, &assets, &serializers,
         registry = std::move(registry)](const RenderedThumbnailCache::Key& key) -> std::optional<PreviewScene>
        {
            const auto* prefab = prefabs.get({key.index, key.generation});
            if (!prefab)
                return std::nullopt;

            try
            {
                return build_preview(*prefab, assets, serializers, registry);
            }
            catch (const std::exception&)
            {
                return std::nullopt;
            }
        },
        [&prefabs](const RenderedThumbnailCache::Key& key) { return prefabs.is_valid({key.index, key.generation}); },
        [&prefabs, &assets](const RenderedThumbnailCache::Key& key) -> uint64_t
        {
            const auto* prefab = prefabs.get({key.index, key.generation});
            if (!prefab)
                return 0;

            uint64_t revision = prefab->revision + 1;
            for (const auto& [reference, asset] : prefab->references)
                revision ^= assets.dependency_revision(asset) + omega::ErasedHandleHash{}(asset) +
                            0x9e3779b97f4a7c15ull + (revision << 6) + (revision >> 2);
            return revision;
        });
}

} // namespace omega_editor
