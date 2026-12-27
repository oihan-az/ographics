#include <omega_shadows/component_serializer/serializers/shadow_settings_serializer.hpp>

#include <omega_serialization/json/json_value.hpp>
#include <omega_shadows/shadows/shadow_map.hpp>
#include <omega_shadows/shadows/shadow_compare.hpp>
#include <omega_shadows/shadows/shadow_filter.hpp>

#include <stdexcept>

namespace omega
{

nlohmann::json serialize_shadow_settings(const ShadowMapSettings& map, const ShadowCompare& compare,
                                         const ShadowFilter& filter)
{
    const char* mode = nullptr;
    switch (filter.mode)
    {
    case ShadowFilterMode::Hard:
        mode = "hard";
        break;
    case ShadowFilterMode::PCF:
        mode = "pcf";
        break;
    case ShadowFilterMode::PCSS:
        mode = "pcss";
        break;
    default:
        throw std::invalid_argument("Unknown shadow filter mode");
    }

    return {
        {"map", {{"resolution", map.resolution}}},
        {"compare", {{"depth_bias", compare.depth_bias}, {"normal_bias", compare.normal_bias}}},
        {"filter",
         {
             {"mode", mode},
             {"radius", filter.radius},
             {"light_size", filter.light_size},
             {"max_radius", filter.max_radius},
             {"blocker_samples", filter.blocker_samples},
             {"filter_samples", filter.filter_samples},
         }},
    };
}

void deserialize_shadow_settings(const nlohmann::json& data, ShadowMapSettings& map, ShadowCompare& compare,
                                 ShadowFilter& filter)
{
    map.resolution = json_uint32(data.at("map").at("resolution"));
    if (map.resolution == 0)
        throw std::invalid_argument("Shadow resolution must be positive");

    const auto& comparison = data.at("compare");
    compare.depth_bias = json_float(comparison.at("depth_bias"));
    compare.normal_bias = json_float(comparison.at("normal_bias"));

    const auto& filtering = data.at("filter");
    const auto mode = filtering.at("mode").get<std::string>();
    if (mode == "hard")
        filter.mode = ShadowFilterMode::Hard;
    else if (mode == "pcf")
        filter.mode = ShadowFilterMode::PCF;
    else if (mode == "pcss")
        filter.mode = ShadowFilterMode::PCSS;
    else
        throw std::invalid_argument("Unknown shadow filter mode");

    filter.radius = json_float(filtering.at("radius"));
    filter.light_size = json_float(filtering.at("light_size"));
    filter.max_radius = json_float(filtering.at("max_radius"));
    filter.blocker_samples = json_uint32(filtering.at("blocker_samples"));
    filter.filter_samples = json_uint32(filtering.at("filter_samples"));
}

} // namespace omega
