#ifndef OMEGA_COMPONENT_SERIALIZATION_REGISTRY_HPP
#define OMEGA_COMPONENT_SERIALIZATION_REGISTRY_HPP

#include <omega_ecs/component/component_system.hpp>
#include <omega_serialization/component/component_serialization_context.hpp>

#include <nlohmann/json.hpp>
#include <omega_serialization/component/serialized_component.hpp>

#include <any>
#include <optional>

#include <cstdint>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <utility>

namespace omega
{

// Register stable names and versions, never C++ RTTI names, as serialized keys
class ComponentSerializationRegistry
{
  public:
    template <typename T>
    void register_component(std::string name, uint32_t version, std::function<nlohmann::json(const T&)> serialize,
                            std::function<T(const nlohmann::json&)> deserialize);

    template <typename T>
    void register_component(std::string name, uint32_t version,
                            std::function<nlohmann::json(const T&, const ComponentSerializationContext&)> serialize,
                            std::function<T(const nlohmann::json&, const ComponentSerializationContext&)> deserialize);

    template <typename T>
    void encode_component(SerializedComponents& components, const T& value,
                          const ComponentSerializationContext& context = {}) const;

    template <typename T>
    std::optional<T> decode_component(const SerializedComponents& components,
                                      const ComponentSerializationContext& context = {}) const;

    // Prepare authoring changes in advance so a batch can be decoded before writing its first component
    std::function<bool(ComponentSystem&, Entity)> prepare_component(const std::string& name,
                                                                    const SerializedComponent& component,
                                                                    const ComponentSerializationContext& context = {},
                                                                    ComponentSystem* components = nullptr) const
    {
        const auto found = m_entries.find(name);
        if (found == m_entries.end() || found->second.version != component.version)
            throw std::invalid_argument("Unknown or incompatible component: " + name);
        if (components)
            found->second.register_storage(*components);
        return found->second.prepare(component.data, context);
    }

    void inspect_references(const ComponentSystem& components, Entity entity,
                            const ComponentSerializationContext& context) const
    {
        for (const auto& [type, storage] : components.storages())
        {
            if (!storage->contains(entity))
                continue;
            bool registered = false;
            for (const auto& [_, entry] : m_entries)
            {
                if (entry.type != type)
                    continue;
                entry.serialize(components, entity, context);
                registered = true;
                break;
            }
            if (!registered)
                throw std::runtime_error(std::string("Cannot check asset use in component: ") + type.name());
        }
    }

    std::map<std::string, std::type_index> registered_types() const
    {
        std::map<std::string, std::type_index> types;
        for (const auto& [key, entry] : m_entries)
            types.emplace(key, entry.type);
        return types;
    }

  private:
    friend class EntityHierarchySerializer;

    using ApplyComponent = std::function<bool(ComponentSystem&, Entity)>;

    struct Entry
    {
        std::type_index type;
        uint32_t version;
        std::function<nlohmann::json(const ComponentSystem&, Entity, const ComponentSerializationContext&)> serialize;
        std::function<nlohmann::json(const void*, const ComponentSerializationContext&)> encode;
        std::function<std::any(const nlohmann::json&, const ComponentSerializationContext&)> decode;
        std::function<ApplyComponent(const nlohmann::json&, const ComponentSerializationContext&)> prepare;
        std::function<void(ComponentSystem&)> register_storage;
    };

    std::map<std::string, Entry> m_entries;
};

} // namespace omega

#include "component_serialization_registry.tpp"

#endif // OMEGA_COMPONENT_SERIALIZATION_REGISTRY_HPP
