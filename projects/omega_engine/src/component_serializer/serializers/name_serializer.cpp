#include <omega/component_serializer/serializers/name_serializer.hpp>
#include <omega/core/name/name.hpp>

namespace omega
{

nlohmann::json serialize_name(const Name& value)
{
    return nlohmann::json{{"value", value.value}};
}

Name deserialize_name(const nlohmann::json& data)
{
    return Name{data.at("value").get<std::string>()};
}

} // namespace omega
