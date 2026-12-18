#include <omega_pbr/component_serializer/serializers/atmosphere_serializer.hpp>
#include <omega_pbr/atmosphere/atmosphere.hpp>
#include <omega_serialization/json/json_math.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

nlohmann::json serialize_atmosphere(const Atmosphere& value)
{
    return nlohmann::json{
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

Atmosphere deserialize_atmosphere(const nlohmann::json& data)
{
    return Atmosphere{
        .planet_radius = json_float(data.at("planet_radius")),
        .atmosphere_radius = json_float(data.at("atmosphere_radius")),
        .rayleigh_scale_height = json_float(data.at("rayleigh_scale_height")),
        .mie_scale_height = json_float(data.at("mie_scale_height")),
        .rayleigh_scattering = vector3_from_json(data.at("rayleigh_scattering")),
        .mie_scattering = json_float(data.at("mie_scattering")),
        .mie_anisotropy = json_float(data.at("mie_anisotropy")),
        .ground_offset = json_float(data.at("ground_offset")),
    };
}

void register_atmosphere_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<Atmosphere>("omega.atmosphere", 1, serialize_atmosphere, deserialize_atmosphere);
}

} // namespace omega
