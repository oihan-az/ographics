#include <omega_shadows/component_serializer/serializers/point_shadow_serializer.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/component_serializer/serializers/shadow_settings_serializer.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

nlohmann::json serialize_point_shadow(const PointShadow& value)
{
    nlohmann::json data = serialize_shadow_settings(value.map, value.compare, value.filter);
    data["near_plane"] = value.near_plane;
    return data;
}

PointShadow deserialize_point_shadow(const nlohmann::json& data)
{
    PointShadow result;
    deserialize_shadow_settings(data, result.map, result.compare, result.filter);
    result.near_plane = json_float(data.at("near_plane"));
    return result;
}

void register_point_shadow_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<PointShadow>("omega.point_shadow", 1, serialize_point_shadow, deserialize_point_shadow);
}

} // namespace omega
