#include <omega_shadows/component_serializer/serializers/directional_shadow_serializer.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_shadows/component_serializer/serializers/shadow_settings_serializer.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <stdexcept>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

nlohmann::json serialize_directional_shadow(const DirectionalShadow& value)
{
    nlohmann::json data = serialize_shadow_settings(value.map, value.compare, value.filter);
    const auto& cascades = value.cascades;
    const char* mode = nullptr;
    switch (cascades.split_mode)
    {
    case CascadeSplitMode::Practical:
        mode = "practical";
        break;
    case CascadeSplitMode::Manual:
        mode = "manual";
        break;
    default:
        throw std::invalid_argument("Unknown cascade split mode");
    }
    data["cascades"] = {
        {"count", cascades.count},
        {"resolution_scale", cascades.resolution_scale},
        {"split_mode", mode},
        {"split_lambda", cascades.split_lambda},
        {"manual_splits", cascades.manual_splits},
        {"blend_fraction", cascades.blend_fraction},
        {"max_occluder_distance", cascades.max_occluder_distance},
        {"max_shadow_distance", cascades.max_shadow_distance},
    };
    return data;
}

DirectionalShadow deserialize_directional_shadow(const nlohmann::json& data)
{
    DirectionalShadow result;
    deserialize_shadow_settings(data, result.map, result.compare, result.filter);
    auto& cascades = result.cascades;
    const auto& settings = data.at("cascades");
    cascades.count = json_uint32(settings.at("count"));
    if (cascades.count == 0)
        throw std::invalid_argument("Cascade count must be positive");

    cascades.resolution_scale = json_float(settings.at("resolution_scale"));
    const auto mode = settings.at("split_mode").get<std::string>();
    if (mode == "practical")
        cascades.split_mode = CascadeSplitMode::Practical;
    else if (mode == "manual")
        cascades.split_mode = CascadeSplitMode::Manual;
    else
        throw std::invalid_argument("Unknown cascade split mode");

    cascades.split_lambda = json_float(settings.at("split_lambda"));
    const auto& splits = settings.at("manual_splits");
    if (!splits.is_array())
        throw std::invalid_argument("Manual cascade splits must be an array");

    for (const auto& split : splits)
        cascades.manual_splits.push_back(json_float(split));

    cascades.blend_fraction = json_float(settings.at("blend_fraction"));
    cascades.max_occluder_distance = json_float(settings.at("max_occluder_distance"));
    cascades.max_shadow_distance = json_float(settings.at("max_shadow_distance"));
    return result;
}

void register_directional_shadow_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<DirectionalShadow>("omega.directional_shadow", 1, serialize_directional_shadow,
                                                   deserialize_directional_shadow);
}

} // namespace omega
