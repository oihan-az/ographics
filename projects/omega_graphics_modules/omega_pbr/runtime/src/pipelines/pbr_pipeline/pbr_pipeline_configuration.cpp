#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline_configuration.hpp>
#include <omega_atmosphere/atmosphere/atmosphere_serializer.hpp>
#include <omega_ibl/settings_io.hpp>
#include <omega_volumetric_fog/settings_io.hpp>
#include <omega_shadows/settings_io.hpp>
#include <nlohmann/json.hpp>

namespace omega
{

PbrPipelineConfiguration decode_pbr_pipeline_configuration(const nlohmann::json& settings)
{
    PbrPipelineConfiguration out;
    if (const auto it = settings.find("atmosphere"); it != settings.end())
        out.atmosphere = deserialize_atmosphere(*it);
    out.fog = decode_fog(settings.value("volumetric_fog", nlohmann::json::object()));
    decode_shadow_maps(settings.value("shadow_maps", nlohmann::json::object()), out.shadow_lod, out.shadow_page_budget);
    if (const auto it = settings.find("ibl"); it != settings.end())
        out.ibl = decode_ibl(*it);
    return out;
}

nlohmann::json encode_pbr_pipeline_configuration(const PbrPipelineConfiguration& settings)
{
    return {{"ibl", encode_ibl(settings.ibl)},
            {"atmosphere", serialize_atmosphere(settings.atmosphere)},
            {"volumetric_fog", encode_fog(settings.fog)},
            {"shadow_maps", encode_shadow_maps(settings.shadow_lod, settings.shadow_page_budget)}};
}

} // namespace omega
