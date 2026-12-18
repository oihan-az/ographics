#ifndef OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP
#define OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP

#include <omega_serialization/asset/asset_reference.hpp>
#include <omega_ecs/entity/entity.hpp>

namespace omega
{

struct ComponentSerializationContext
{
    AssetReferenceWriter write_asset = {};
    AssetReferenceReader read_asset = {};
    std::function<std::string(Entity)> write_entity = {};
    std::function<Entity(const std::string&)> read_entity = {};

    template <typename T> nlohmann::json serialize_asset(T handle) const
    {
        return serialize_asset_reference(handle, write_asset);
    }

    template <typename T> T deserialize_asset(const nlohmann::json& data) const
    {
        return deserialize_asset_reference<T>(data, read_asset);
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
