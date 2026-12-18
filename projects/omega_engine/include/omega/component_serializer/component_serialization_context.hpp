#ifndef OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP
#define OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP

#include <omega/asset_serializer/asset_reference.hpp>
#include <omega/core/entity/entity.hpp>

namespace omega
{

struct ComponentSerializationContext
{
    const ProjectAssetRegistry* assets = nullptr;
    // Optional writer used by an explicit save to persist new asset references
    AssetReferenceWriter write_asset = {};
    // Hierarchies may provide local reference tables instead of a project registry
    std::function<AssetId(const PersistentAssetId&)> read_asset = {};
    std::function<std::string(Entity)> write_entity = {};
    std::function<Entity(const std::string&)> read_entity = {};

    template <typename T> nlohmann::json serialize_asset(T handle) const
    {
        if (!handle.is_valid())
            return nullptr;

        if (write_asset)
            return write_asset(AssetId::from(handle));
        if (assets)
            return assets->identify(handle);

        throw std::invalid_argument("No asset reference writer");
    }

    template <typename T> T deserialize_asset(const nlohmann::json& data) const
    {
        if (data.is_null())
            return {};

        const auto id = data.get<PersistentAssetId>();
        if (read_asset)
        {
            const auto handle = read_asset(id);
            if (handle.type != typeid(T))
                throw std::invalid_argument("Incompatible asset reference: " + id);

            const T result{handle.index, handle.generation};
            if (!result.is_valid())
                throw std::invalid_argument("Invalid asset reference: " + id);

            return result;
        }
        if (assets)
            return assets->resolve<T>(id);

        throw std::invalid_argument("No asset reference reader");
    }

    nlohmann::json serialize_entity(Entity entity) const
    {
        if (!entity.is_valid())
            return nullptr;
        if (!write_entity)
            throw std::invalid_argument("No entity reference writer");

        return write_entity(entity);
    }

    Entity deserialize_entity(const nlohmann::json& data) const
    {
        if (data.is_null())
            return {};
        if (!read_entity)
            throw std::invalid_argument("No entity reference reader");

        return read_entity(data.get<std::string>());
    }
};

} // namespace omega

#endif // OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP
