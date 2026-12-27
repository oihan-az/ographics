#pragma once

#include <omega_ibl/ibl/ibl_settings.hpp>
#include <nlohmann/json_fwd.hpp>

namespace omega
{
IblSettings decode_ibl(const nlohmann::json&);
nlohmann::json encode_ibl(const IblSettings&);
} // namespace omega
