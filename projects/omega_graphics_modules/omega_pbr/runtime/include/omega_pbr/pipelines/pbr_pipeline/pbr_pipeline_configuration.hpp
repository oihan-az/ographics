#ifndef OMEGA_PBR_PIPELINE_CONFIGURATION_HPP
#define OMEGA_PBR_PIPELINE_CONFIGURATION_HPP

#include <omega_pbr/features/volumetric/volumetric_fog_feature.hpp>
#include <omega_pbr/atmosphere/atmosphere.hpp>
#include <omega_pbr/shadows/shadow_lod.hpp>

#include <nlohmann/json_fwd.hpp>
#include <omega_pbr/ibl/ibl_settings.hpp>
#include <optional>

namespace omega
{

struct PbrPipelineConfiguration
{
    VolumetricFogSettings fog;
    AtmosphereSettings atmosphere;
    ShadowLodSettings shadow_lod;
    std::optional<uint32_t> shadow_page_budget;
    IblSettings ibl{};
};

PbrPipelineConfiguration decode_pbr_pipeline_configuration(const nlohmann::json& settings);
nlohmann::json encode_pbr_pipeline_configuration(const PbrPipelineConfiguration& settings);

} // namespace omega

#endif // OMEGA_PBR_PIPELINE_CONFIGURATION_HPP
