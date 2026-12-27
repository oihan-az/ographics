#include <omega_shadows/component_serializer/serializers/shadow_caster_serializer.hpp>

#include <stdexcept>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

nlohmann::json serialize_shadow_caster(const ShadowCaster&)
{
    return nlohmann::json::object();
}

ShadowCaster deserialize_shadow_caster(const nlohmann::json& data)
{
    if (!data.is_object() || !data.empty())
        throw std::invalid_argument("Invalid shadow caster payload");

    return {};
}

void register_shadow_caster_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<ShadowCaster>("omega.shadow_caster", 1, serialize_shadow_caster,
                                              deserialize_shadow_caster);
}

} // namespace omega
