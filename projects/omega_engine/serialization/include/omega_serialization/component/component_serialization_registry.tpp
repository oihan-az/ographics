#ifndef OMEGA_COMPONENT_SERIALIZATION_REGISTRY_TPP
#define OMEGA_COMPONENT_SERIALIZATION_REGISTRY_TPP

namespace omega
{

template <typename T>
void ComponentSerializationRegistry::register_component(std::string name, uint32_t version,
                                                        std::function<nlohmann::json(const T&)> serialize,
                                                        std::function<T(const nlohmann::json&)> deserialize)
{
    if (name.empty() || version == 0 || !serialize || !deserialize)
        throw std::invalid_argument("Invalid component serializer registration");

    register_component<T>(
        std::move(name), version,
        [serialize = std::move(serialize)](const T& value, const ComponentSerializationContext&)
        { return serialize(value); },
        [deserialize = std::move(deserialize)](const nlohmann::json& data, const ComponentSerializationContext&)
        { return deserialize(data); });
}

template <typename T>
void ComponentSerializationRegistry::register_component(
    std::string name, uint32_t version,
    std::function<nlohmann::json(const T&, const ComponentSerializationContext&)> serialize,
    std::function<T(const nlohmann::json&, const ComponentSerializationContext&)> deserialize)
{
    if (name.empty() || version == 0 || !serialize || !deserialize)
        throw std::invalid_argument("Invalid component serializer registration");

    const std::type_index type = typeid(T);
    for (const auto& [key, entry] : m_entries)
    {
        if (key == name || entry.type == type)
            throw std::invalid_argument("Component serializer already registered: " + name);
    }

    m_entries.emplace(
        std::move(name),
        Entry{
            .type = type,
            .version = version,
            .serialize = [serialize](const ComponentSystem& components, Entity entity,
                                     const ComponentSerializationContext& context)
            { return serialize(*components.get<T>(entity), context); },
            .encode =
                [serialize = std::move(serialize)](const void* value, const ComponentSerializationContext& context)
            { return serialize(*static_cast<const T*>(value), context); },
            .decode = [deserialize](const nlohmann::json& data, const ComponentSerializationContext& context)
            { return std::any(deserialize(data, context)); },
            .prepare = [deserialize = std::move(deserialize)](
                           const nlohmann::json& data, const ComponentSerializationContext& context) -> ApplyComponent
            {
                T value = deserialize(data, context);

                return [value = std::move(value)](ComponentSystem& components, Entity entity) mutable
                {
                    if (components.has_requested<T>(entity))
                    {
                        if (auto* pending = components.get_pending<T>(entity))
                        {
                            *pending = std::move(value);
                            return true;
                        }
                        if (auto* committed = components.get<T>(entity))
                        {
                            *committed = std::move(value);
                            return components.mark_dirty<T>(entity);
                        }
                    }
                    return components.add<T>(entity, std::move(value));
                };
            },
            .register_storage = [](ComponentSystem& components) { static_cast<void>(components.get_storage<T>()); },
        });
}

template <typename T>
void ComponentSerializationRegistry::encode_component(SerializedComponents& components, const T& value,
                                                      const ComponentSerializationContext& context) const
{
    for (const auto& [name, entry] : m_entries)
    {
        if (entry.type != typeid(T))
            continue;

        if (components.contains(name))
            throw std::invalid_argument("Duplicate serialized component: " + name);

        components.emplace(name, SerializedComponent{entry.version, entry.encode(&value, context)});
        return;
    }
    throw std::invalid_argument("No serializer for component");
}

template <typename T>
std::optional<T> ComponentSerializationRegistry::decode_component(const SerializedComponents& components,
                                                                  const ComponentSerializationContext& context) const
{
    for (const auto& [name, entry] : m_entries)
    {
        if (entry.type != typeid(T))
            continue;

        const auto component = components.find(name);
        if (component == components.end())
            return std::nullopt;
        if (component->second.version != entry.version)
            throw std::invalid_argument("Unsupported component version: " + name);

        return std::any_cast<T>(entry.decode(component->second.data, context));
    }
    return std::nullopt;
}

} // namespace omega

#endif // OMEGA_COMPONENT_SERIALIZATION_REGISTRY_TPP
