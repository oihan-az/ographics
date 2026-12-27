#pragma once

#include <omega_shadows/shadows/shadow_lod.hpp>
#include <optional>
#include <cstdint>
#include <nlohmann/json_fwd.hpp>

namespace omega
{
void decode_shadow_maps(const nlohmann::json&, ShadowLodSettings&, std::optional<uint32_t>&);
nlohmann::json encode_shadow_maps(const ShadowLodSettings&, std::optional<uint32_t>);
} // namespace omega
