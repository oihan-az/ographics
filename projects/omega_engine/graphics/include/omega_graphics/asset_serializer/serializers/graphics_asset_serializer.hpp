#ifndef OMEGA_GRAPHICS_ASSET_SERIALIZER_HPP
#define OMEGA_GRAPHICS_ASSET_SERIALIZER_HPP

#include <omega_serialization/asset/asset_serialization_registry.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>

namespace omega
{

const char* residency_policy_key(ResidencyPolicy policy);
ResidencyPolicy deserialize_residency_policy(const PersistentAssetDesc& desc);

// Common runtime operations, independent of concrete graphics asset type
template <typename THandle> AssetSerializer<THandle> make_graphics_asset_serializer(GraphicsAssetSystem& assets)
{
    AssetSerializer<THandle> entry;
    entry.inspect = [&assets](THandle handle) -> std::optional<AssetRuntimeState>
    {
        const auto* info = assets.inspect(handle);
        if (!info)
            return std::nullopt;
        return AssetRuntimeState{
            info->options.name, info->revision, {{"policy", residency_policy_key(info->options.policy)}}};
    };
    entry.rename = [&assets](THandle handle, std::string name)
    {
        return assets.rename(ErasedHandle::from(handle), std::move(name));
    };
    entry.retain = [&assets](THandle handle)
    {
        return assets.retain(handle);
    };
    entry.release = [&assets](THandle handle)
    {
        assets.release(handle);
    };
    entry.set_listed = [&assets](THandle handle, bool listed)
    {
        assets.set_listed(ErasedHandle::from(handle), listed);
    };
    entry.finalize = [&assets](THandle handle, const PersistentAssetDesc& desc)
    {
        if (!assets.set_policy(handle, deserialize_residency_policy(desc)))
            throw std::runtime_error("Could not restore project asset residency policy");
    };
    entry.reset = [&assets](THandle handle)
    {
        assets.set_policy(handle, ResidencyPolicy::OnDemand);
    };
    entry.destroy = [&assets](THandle handle)
    {
        assets.destroy(handle);
    };
    return entry;
}

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_SERIALIZER_HPP
