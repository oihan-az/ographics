#ifndef OMEGA_ASSET_SERIALIZATION_REGISTRY_TPP
#define OMEGA_ASSET_SERIALIZATION_REGISTRY_TPP

namespace omega
{

template <typename THandle> THandle AssetSerializationRegistry::as_handle(ErasedHandle id)
{
    if (id.type != typeid(THandle))
        throw std::invalid_argument("Incompatible runtime asset handle");
    return {id.index, id.generation};
}

template <typename THandle>
void AssetSerializationRegistry::register_serializer(std::string key, AssetSerializer<THandle> serializer)
{
    if (key.empty() || !serializer.inspect || !serializer.rename || !serializer.retain || !serializer.release ||
        !serializer.dependencies || !serializer.capture || !serializer.restore || !serializer.finalize ||
        !serializer.reset || !serializer.destroy)
        throw std::invalid_argument("Incomplete asset serialization entry");

    AssetSerializationEntry entry;
    entry.handle_type = typeid(THandle);
    entry.key = std::move(key);
    entry.allow_unloaded = serializer.allow_unloaded;
    entry.inspect = [fn = std::move(serializer.inspect)](ErasedHandle id)
    {
        return fn(as_handle<THandle>(id));
    };
    entry.rename = [fn = std::move(serializer.rename)](ErasedHandle id, std::string name)
    {
        return fn(as_handle<THandle>(id), std::move(name));
    };
    entry.retain = [fn = std::move(serializer.retain)](ErasedHandle id)
    {
        return fn(as_handle<THandle>(id));
    };
    entry.release = [fn = std::move(serializer.release)](ErasedHandle id)
    {
        fn(as_handle<THandle>(id));
    };
    if (serializer.set_listed)
        entry.set_listed = [fn = std::move(serializer.set_listed)](ErasedHandle id, bool listed)
        {
            fn(as_handle<THandle>(id), listed);
        };
    entry.dependencies = std::move(serializer.dependencies);
    entry.capture = [fn = std::move(serializer.capture)](ErasedHandle id, const PersistentAssetDesc* previous,
                                                         bool changed, const AssetSerializationContext& context)
    {
        return fn(as_handle<THandle>(id), previous, changed, context);
    };
    entry.restore =
        [fn = std::move(serializer.restore)](const PersistentAssetDesc& desc, const PersistentAssetRegistry& registry)
    {
        return ErasedHandle::from(fn(desc, registry));
    };
    entry.finalize = [fn = std::move(serializer.finalize)](ErasedHandle id, const PersistentAssetDesc& desc)
    {
        fn(as_handle<THandle>(id), desc);
    };
    entry.reset = [fn = std::move(serializer.reset)](ErasedHandle id)
    {
        fn(as_handle<THandle>(id));
    };
    entry.destroy = [fn = std::move(serializer.destroy)](ErasedHandle id)
    {
        fn(as_handle<THandle>(id));
    };
    add(std::move(entry));
}

} // namespace omega

#endif // OMEGA_ASSET_SERIALIZATION_REGISTRY_TPP
