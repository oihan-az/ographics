#include <omega_ibl/settings_io.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>

namespace omega
{
using Json = nlohmann::json;
IblSettings decode_ibl(const Json& value)
{
    IblSettings s{};
    if (value.is_object())
    {
        if (const auto flag = value.find("enabled"); flag != value.end() && flag->is_boolean())
            s.enabled = flag->get<bool>();
        const auto number = [&](const char* key, double fallback)
        {
            const auto v = value.find(key);
            return v != value.end() && v->is_number() ? v->get<double>() : fallback;
        };
        s.diffuse_intensity =
            static_cast<float>(std::clamp(number("diffuse_intensity", s.diffuse_intensity), 0.0, 8.0));
        s.specular_intensity =
            static_cast<float>(std::clamp(number("specular_intensity", s.specular_intensity), 0.0, 8.0));
        s.diffuse_samples = static_cast<int>(std::clamp(number("diffuse_samples", s.diffuse_samples), 1.0, 1024.0));
        s.specular_samples = static_cast<int>(std::clamp(number("specular_samples", s.specular_samples), 1.0, 1024.0));
    }
    return s;
}

Json encode_ibl(const IblSettings& s)
{
    return {{"enabled", s.enabled},
            {"diffuse_intensity", s.diffuse_intensity},
            {"specular_intensity", s.specular_intensity},
            {"diffuse_samples", s.diffuse_samples},
            {"specular_samples", s.specular_samples}};
}

} // namespace omega
