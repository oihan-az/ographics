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
    decode_shadow_maps(settings.value("shadow_maps", nlohmann::json::object()), out.shadow_lod, out.shadow_page_budget,
                       out.shadow_atlas);
    if (const auto it = settings.find("ibl"); it != settings.end())
        out.ibl = decode_ibl(*it);
    if (const auto it = settings.find("pbr_surface"); it != settings.end() && it->is_object())
    {
        auto& s = out.surface;
        if (const auto flag = it->find("specular_aa"); flag != it->end() && flag->is_boolean())
            s.specular_aa = flag->get<bool>();
        const auto scale = [&](const char* key, float fallback)
        {
            const auto v = it->find(key);
            if (v == it->end() || !v->is_number())
                return fallback;
            const double n = v->get<double>();
            return std::isfinite(n) ? static_cast<float>(std::clamp(n, 0.0, 4.0)) : fallback;
        };
        s.normal_variance_scale = scale("normal_variance_scale", s.normal_variance_scale);
        s.mip_variance_scale = scale("mip_variance_scale", s.mip_variance_scale);
    }
    return out;
}

nlohmann::json encode_pbr_pipeline_configuration(const PbrPipelineConfiguration& settings)
{
    const auto surface = validated_pbr_surface(settings.surface);
    return {
        {"pbr_surface",
         {{"specular_aa", surface.specular_aa},
          {"normal_variance_scale", surface.normal_variance_scale},
          {"mip_variance_scale", surface.mip_variance_scale}}},
        {"ibl", encode_ibl(settings.ibl)},
        {"atmosphere", serialize_atmosphere(settings.atmosphere)},
        {"volumetric_fog", encode_fog(settings.fog)},
        {"shadow_maps", encode_shadow_maps(settings.shadow_lod, settings.shadow_page_budget, settings.shadow_atlas)}};
}

} // namespace omega
