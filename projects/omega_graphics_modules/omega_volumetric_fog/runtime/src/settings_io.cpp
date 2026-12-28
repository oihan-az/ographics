#include <omega_volumetric_fog/settings_io.hpp>
#include <nlohmann/json.hpp>
#include <array>
#include <stdexcept>

namespace omega
{
using Json = nlohmann::json;
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(FroxelGridSettings, tile_size, depth_slices, max_distance,
                                                depth_distribution)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(VolumetricSamplingSettings, jitter_strength)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(VolumetricTemporalSettings, enabled, blend_factor,
                                                variance_clipping_enabled, variance_gamma, absolute_uncertainty,
                                                relative_uncertainty)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(VolumetricLightingSettings, punctual_attenuation_scale,
                                                spot_cone_filter_scale, spot_cone_filter_start, spot_cone_filter_end,
                                                spot_cone_axial_samples, spot_cone_angular_samples)
namespace
{
Vector3 read_vector(const Json& value)
{
    if (!value.is_array() || value.size() != 3)
        throw std::invalid_argument("Expected three volumetric settings values");
    const auto vector = value.get<std::array<float, 3>>();
    return {vector[0], vector[1], vector[2]};
}

void read_medium(const Json& json, VolumetricMediumSettings& medium)
{
    medium.extinction = json.value("extinction", medium.extinction);
    medium.anisotropy = json.value("anisotropy", medium.anisotropy);
    medium.base_height = json.value("base_height", medium.base_height);
    medium.height_falloff = json.value("height_falloff", medium.height_falloff);
    if (const auto value = json.find("scattering_albedo"); value != json.end())
        medium.scattering_albedo = read_vector(*value);
}

} // namespace

VolumetricFogSettings decode_fog(const Json& fog)
{
    VolumetricFogSettings result{};
    result.enabled = fog.value("enabled", result.enabled);
    result.grid = fog.value("grid", result.grid);
    result.sampling = fog.value("sampling", result.sampling);
    result.temporal = fog.value("temporal", result.temporal);
    result.lighting = fog.value("lighting", result.lighting);
    read_medium(fog.value("medium", Json::object()), result.medium);
    const auto spatial = fog.value("spatial_filter", Json::object());
    result.spatial_filter.strength = spatial.value("strength", result.spatial_filter.strength);
    if (const auto value = spatial.find("axis_scale"); value != spatial.end())
        result.spatial_filter.axis_scale = read_vector(*value);

    if (result.grid.tile_size < 4 || result.grid.tile_size > 64 || result.grid.depth_slices < 1 ||
        result.grid.depth_slices > 512)
        throw std::invalid_argument("Invalid persisted froxel grid dimensions");

    validate_volumetric_fog_settings(result);
    return result;
}

Json encode_fog(const VolumetricFogSettings& fog)
{
    const auto& medium = fog.medium;
    const auto& spatial = fog.spatial_filter;
    return {
        {"enabled", fog.enabled},
        {"grid", fog.grid},
        {"medium",
         {{"extinction", medium.extinction},
          {"scattering_albedo", {medium.scattering_albedo.x, medium.scattering_albedo.y, medium.scattering_albedo.z}},
          {"anisotropy", medium.anisotropy},
          {"base_height", medium.base_height},
          {"height_falloff", medium.height_falloff}}},
        {"sampling", fog.sampling},
        {"temporal", fog.temporal},
        {"lighting", fog.lighting},
        {"spatial_filter",
         {{"strength", spatial.strength},
          {"axis_scale", {spatial.axis_scale.x, spatial.axis_scale.y, spatial.axis_scale.z}}}}};
}

} // namespace omega
