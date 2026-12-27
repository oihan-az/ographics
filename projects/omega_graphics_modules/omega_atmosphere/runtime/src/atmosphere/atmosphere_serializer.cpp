#include <omega_atmosphere/atmosphere/atmosphere_serializer.hpp>
#include <omega_atmosphere/atmosphere/atmosphere.hpp>
#include <omega_serialization/json/json_math.hpp>

#include <omega/core/uuid.hpp>
#include <stdexcept>

namespace omega
{

nlohmann::json serialize_atmosphere(const AtmosphereSettings& value)
{
    return nlohmann::json{
        {"enabled", value.enabled},
        {"cubemap_resolution", value.cubemap_resolution},
        {"sun_id", value.sun_id},
        {"view_samples", value.view_samples},
        {"sun_samples", value.sun_samples},
        {"planet_radius", value.planet_radius},
        {"atmosphere_radius", value.atmosphere_radius},
        {"rayleigh_scale_height", value.rayleigh_scale_height},
        {"mie_scale_height", value.mie_scale_height},
        {"rayleigh_scattering", vector3_to_json(value.rayleigh_scattering)},
        {"mie_scattering", value.mie_scattering},
        {"mie_anisotropy", value.mie_anisotropy},
        {"ground_offset", value.ground_offset},
    };
}

AtmosphereSettings deserialize_atmosphere(const nlohmann::json& data)
{
    if (!data.is_object())
        throw std::invalid_argument("Expected atmosphere settings object");
    AtmosphereSettings s;
    if (const auto it = data.find("cubemap_resolution"); it != data.end())
    {
        if (!it->is_number_integer() || *it < 1 || *it > AtmosphereSettings::cubemap_resolutions.back() ||
            !AtmosphereSettings::valid_resolution(it->get<int>()))
            throw std::invalid_argument("Invalid atmosphere cubemap resolution");
        s.cubemap_resolution = it->get<int>();
    }
    s.enabled = data.value("enabled", s.enabled);
    s.sun_id = data.value("sun_id", s.sun_id);
    if (!s.sun_id.empty() && (!is_canonical_uuid(s.sun_id) || s.sun_id == nil_uuid))
        throw std::invalid_argument("Invalid atmosphere sun UUID");

    const auto samples = [&](const char* key, int fallback, int limit)
    {
        const auto it = data.find(key);
        if (it == data.end())
            return fallback;
        if (!it->is_number_integer() || *it < 1 || *it > limit)
            throw std::invalid_argument("Invalid atmosphere sample count");
        return it->get<int>();
    };
    s.view_samples = samples("view_samples", s.view_samples, 64);
    s.sun_samples = samples("sun_samples", s.sun_samples, 32);
    const auto read = [&](const char* key, float& value)
    {
        if (data.contains(key))
            value = json_float(data.at(key));
    };
    read("planet_radius", s.planet_radius);
    read("atmosphere_radius", s.atmosphere_radius);
    read("rayleigh_scale_height", s.rayleigh_scale_height);
    read("mie_scale_height", s.mie_scale_height);
    read("mie_scattering", s.mie_scattering);
    read("mie_anisotropy", s.mie_anisotropy);
    read("ground_offset", s.ground_offset);
    if (data.contains("rayleigh_scattering"))
        s.rayleigh_scattering = vector3_from_json(data.at("rayleigh_scattering"));
    const auto& r = s.rayleigh_scattering;
    if (s.planet_radius <= 0 || s.atmosphere_radius <= s.planet_radius || s.rayleigh_scale_height <= 0 ||
        s.mie_scale_height <= 0 || s.ground_offset < 0 || s.mie_anisotropy <= -1 || s.mie_anisotropy >= 1 ||
        s.mie_scattering < 0 || r.x < 0 || r.y < 0 || r.z < 0)
        throw std::invalid_argument("Invalid atmosphere parameters");
    return s;
}

} // namespace omega
