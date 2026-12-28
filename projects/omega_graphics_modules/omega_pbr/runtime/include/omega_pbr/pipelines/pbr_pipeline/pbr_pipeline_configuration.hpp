#ifndef OMEGA_PBR_PIPELINE_CONFIGURATION_HPP
#define OMEGA_PBR_PIPELINE_CONFIGURATION_HPP

#include <omega_dithering/settings.hpp>
#include <omega_tone_mapping/settings.hpp>
#include <omega_volumetric_fog/features/volumetric/volumetric_fog_feature.hpp>
#include <omega_atmosphere/atmosphere/atmosphere.hpp>
#include <omega_shadows/shadows/atlas/shadow_atlas.hpp>
#include <omega_shadows/shadows/shadow_lod.hpp>

#include <nlohmann/json_fwd.hpp>
#include <omega_pbr_surface/pbr_surface_settings.hpp>
#include <omega_ibl/ibl/ibl_settings.hpp>
#include <optional>

namespace omega
{

struct PbrPipelineConfiguration
{
    VolumetricFogSettings fog;
    AtmosphereSettings atmosphere;
    ShadowLodSettings shadow_lod;
    std::optional<uint32_t> shadow_page_budget;
    AutoExposureSettings auto_exposure{};
    ToneMappingSettings tone_mapping{};
    IblSettings ibl{};
    PbrSurfaceSettings surface{};
    ShadowAtlasSettings shadow_atlas{};
    DitheringSettings dithering{};
};

PbrPipelineConfiguration decode_pbr_pipeline_configuration(const nlohmann::json& settings);
nlohmann::json encode_pbr_pipeline_configuration(const PbrPipelineConfiguration& settings);

} // namespace omega

#endif // OMEGA_PBR_PIPELINE_CONFIGURATION_HPP
