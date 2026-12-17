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
            .serialize = [serialize = std::move(serialize)](const ComponentSystem& components, Entity entity)
            { return serialize(*components.get<T>(entity)); },
            .prepare = [deserialize = std::move(deserialize)](const nlohmann::json& data) -> ApplyComponent
            {
                T value = deserialize(data);

                return [value = std::move(value)](ComponentSystem& components, Entity entity) mutable
                {
                    return components.add<T>(entity, std::move(value));
                };
            },
            .register_storage = [](ComponentSystem& components) { static_cast<void>(components.get_storage<T>()); },
        });
}

} // namespace omega

#endif // OMEGA_COMPONENT_SERIALIZATION_REGISTRY_TPP
