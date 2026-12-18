#ifndef OMEGA_MATERIAL_ASSET_PERSISTENCE_HPP
#define OMEGA_MATERIAL_ASSET_PERSISTENCE_HPP

#include <omega_graphics/asset_serializer/serializers/graphics_asset_serializer.hpp>

namespace omega
{

template <typename T, typename TRead, typename TWrite, typename TDependencies>
AssetSerializer<MaterialHandle<T>> make_material_asset_persistence(GraphicsAssetSystem& assets, TRead read,
                                                                   TWrite write, TDependencies dependencies)
{
    auto entry = make_graphics_asset_serializer<MaterialHandle<T>>(assets);
    entry.dependencies = std::move(dependencies);
    entry.capture = [&assets, write](MaterialHandle<T> handle, const PersistentAssetDesc*, bool,
                                     const AssetSerializationContext& context)
    {
        const auto* value = assets.get(handle);
        if (!value)
            throw std::invalid_argument("Invalid material asset");
        return write(*value, context.write_asset);
    };
    entry.restore = [&assets, read](const PersistentAssetDesc& desc, const PersistentAssetRegistry& registry)
    {
        (void)deserialize_residency_policy(desc);
        return assets.create(read(desc.data, registry.reference_reader()),
                             AssetOptions{desc.name, ResidencyPolicy::OnDemand});
    };
    return entry;
}

} // namespace omega

#endif // OMEGA_MATERIAL_ASSET_PERSISTENCE_HPP
