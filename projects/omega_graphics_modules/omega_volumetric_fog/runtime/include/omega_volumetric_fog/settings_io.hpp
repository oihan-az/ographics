#pragma once

#include <omega_volumetric_fog/features/volumetric/volumetric_fog_feature.hpp>
#include <nlohmann/json_fwd.hpp>

namespace omega
{
VolumetricFogSettings decode_fog(const nlohmann::json& fog);
nlohmann::json encode_fog(const VolumetricFogSettings& fog);
} // namespace omega
