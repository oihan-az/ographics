#include <omega_graphics/asset_serializer/serializers/texture_asset_persistence.hpp>
#include <omega_graphics/asset_serializer/serializers/graphics_asset_serializer.hpp>
#include <omega_graphics/assets/loading/processed_asset_store.hpp>

namespace omega
{

AssetSerializer<TextureHandle> make_texture_asset_persistence(GraphicsAssetSystem& assets)
{
    auto entry = make_graphics_asset_serializer<TextureHandle>(assets);
    entry.dependencies = [](const nlohmann::json&)
    {
        return std::vector<PersistentAssetId>{};
    };
    entry.capture = [&assets](TextureHandle handle, const PersistentAssetDesc* previous, bool changed,
                              const AssetSerializationContext& context) -> nlohmann::json
    {
        if (!changed && previous)
            return previous->data;
        const auto [blob, path] = context.create_blob();
        ProcessedAssetStore::save(path, assets.snapshot(handle));
        return {{"blob", blob}};
    };
    entry.restore = [&assets](const PersistentAssetDesc& desc, const PersistentAssetRegistry& registry)
    {
        (void)deserialize_residency_policy(desc);
        auto value =
            ProcessedAssetStore::open_texture(registry.blob_path(desc.data.at("blob").get<PersistentAssetId>()));
        return assets.create(std::move(value.metadata), std::move(value.source),
                             AssetOptions{desc.name, ResidencyPolicy::OnDemand});
    };
    return entry;
}

} // namespace omega
