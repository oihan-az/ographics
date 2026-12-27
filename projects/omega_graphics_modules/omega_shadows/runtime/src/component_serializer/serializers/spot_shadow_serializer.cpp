#include <omega_shadows/component_serializer/serializers/spot_shadow_serializer.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>
#include <omega_shadows/component_serializer/serializers/shadow_settings_serializer.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

nlohmann::json serialize_spot_shadow(const SpotShadow& value)
{
    nlohmann::json data = serialize_shadow_settings(value.map, value.compare, value.filter);
    data["near_plane"] = value.near_plane;
    return data;
}

SpotShadow deserialize_spot_shadow(const nlohmann::json& data)
{
    SpotShadow result;
    deserialize_shadow_settings(data, result.map, result.compare, result.filter);
    result.near_plane = json_float(data.at("near_plane"));
    return result;
}

void register_spot_shadow_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<SpotShadow>("omega.spot_shadow", 1, serialize_spot_shadow, deserialize_spot_shadow);
}

} // namespace omega
