#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline_configuration.hpp>
#include <omega_pbr/shadows/atlas/shadow_atlas.hpp>

#include <omega_pbr/atmosphere/atmosphere_serializer.hpp>
#include <nlohmann/json.hpp>

#include <array>
#include <stdexcept>
#include <utility>

namespace omega
{

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(FroxelGridSettings, tile_size, depth_slices, max_distance,
                                                depth_distribution)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(VolumetricSamplingSettings, jitter_strength)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(VolumetricTemporalSettings, enabled, blend_factor,
                                                variance_clipping_enabled, variance_gamma, absolute_uncertainty,
                                                relative_uncertainty)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(VolumetricLightingSettings, punctual_attenuation_scale,
                                                spot_cone_filter_scale, spot_cone_filter_start, spot_cone_filter_end,
                                                spot_cone_axial_samples, spot_cone_angular_samples)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ShadowLodSettings, enabled, min_resolution, resolution_scale,
                                                upgrade_threshold, downgrade_threshold, downgrade_delay_frames,
                                                culling_enabled, cull_threshold, restore_threshold, cull_delay_frames)

namespace
{

using Json = nlohmann::json;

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

PbrPipelineConfiguration decode_pbr_pipeline_configuration(const nlohmann::json& settings)
{
    PbrPipelineConfiguration out;
    if (const auto it = settings.find("atmosphere"); it != settings.end())
        out.atmosphere = deserialize_atmosphere(*it);
    const auto fog = settings.value("volumetric_fog", Json::object());
    out.fog.grid = fog.value("grid", out.fog.grid);
    out.fog.sampling = fog.value("sampling", out.fog.sampling);
    out.fog.temporal = fog.value("temporal", out.fog.temporal);
    out.fog.lighting = fog.value("lighting", out.fog.lighting);
    read_medium(fog.value("medium", Json::object()), out.fog.medium);
    const auto spatial = fog.value("spatial_filter", Json::object());
    out.fog.spatial_filter.strength = spatial.value("strength", out.fog.spatial_filter.strength);
    if (const auto value = spatial.find("axis_scale"); value != spatial.end())
        out.fog.spatial_filter.axis_scale = read_vector(*value);

    const auto shadow = settings.value("shadow_maps", Json::object());
    out.shadow_lod = shadow.value("lod", out.shadow_lod);
    if (const auto budget = shadow.find("page_budget"); budget != shadow.end())
    {
        if (!budget->is_number_integer() || *budget < 1 || *budget > ShadowAtlasSettings{}.max_atlases)
            throw std::invalid_argument("Invalid shadow atlas page budget");
        out.shadow_page_budget = budget->get<uint32_t>();
    }

    if (out.fog.grid.tile_size < 4 || out.fog.grid.tile_size > 64 || out.fog.grid.depth_slices < 1 ||
        out.fog.grid.depth_slices > 512)
        throw std::invalid_argument("Invalid persisted froxel grid dimensions");

    validate_volumetric_fog_settings(out.fog);
    if (const auto it = settings.find("ibl"); it != settings.end() && it->is_object())
    {
        auto& s = out.ibl;
        if (const auto flag = it->find("enabled"); flag != it->end() && flag->is_boolean())
            s.enabled = flag->get<bool>();
        const auto number = [&](const char* key, double fallback)
        {
            const auto v = it->find(key);
            return v != it->end() && v->is_number() ? v->get<double>() : fallback;
        };
        s.diffuse_intensity =
            static_cast<float>(std::clamp(number("diffuse_intensity", s.diffuse_intensity), 0.0, 8.0));
        s.specular_intensity =
            static_cast<float>(std::clamp(number("specular_intensity", s.specular_intensity), 0.0, 8.0));
        s.diffuse_samples = static_cast<int>(std::clamp(number("diffuse_samples", s.diffuse_samples), 1.0, 1024.0));
        s.specular_samples = static_cast<int>(std::clamp(number("specular_samples", s.specular_samples), 1.0, 1024.0));
    }
    return out;
}

nlohmann::json encode_pbr_pipeline_configuration(const PbrPipelineConfiguration& settings)
{
    const auto& fog = settings.fog;
    const auto& medium = fog.medium;
    const auto& spatial = fog.spatial_filter;
    Json shadow = {{"lod", settings.shadow_lod}};
    if (settings.shadow_page_budget)
        shadow["page_budget"] = *settings.shadow_page_budget;

    return {
        {"ibl",
         {{"enabled", settings.ibl.enabled},
          {"diffuse_intensity", settings.ibl.diffuse_intensity},
          {"specular_intensity", settings.ibl.specular_intensity},
          {"diffuse_samples", settings.ibl.diffuse_samples},
          {"specular_samples", settings.ibl.specular_samples}}},
        {"atmosphere", serialize_atmosphere(settings.atmosphere)},
        {"volumetric_fog",
         {{"grid", fog.grid},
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
            {"axis_scale", {spatial.axis_scale.x, spatial.axis_scale.y, spatial.axis_scale.z}}}}}},
        {"shadow_maps", std::move(shadow)}};
}

} // namespace omega
