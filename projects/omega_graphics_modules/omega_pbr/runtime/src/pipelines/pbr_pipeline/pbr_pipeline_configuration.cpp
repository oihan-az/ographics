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
    if (const auto it = settings.find("dithering"); it != settings.end() && it->is_object())
    {
        if (const auto flag = it->find("enabled"); flag != it->end() && flag->is_boolean())
            out.dithering.enabled = flag->get<bool>();
    }
    if (const auto it = settings.find("atmosphere"); it != settings.end())
        out.atmosphere = deserialize_atmosphere(*it);
    const auto read_float = [](const nlohmann::json& obj, const char* key, float& value)
    {
        const auto it = obj.find(key);
        if (it != obj.end() && it->is_number() && std::isfinite(it->get<float>()))
            value = it->get<float>();
    };
    if (const auto it = settings.find("auto_exposure"); it != settings.end() && it->is_object())
    {
        auto& s = out.auto_exposure;
        read_float(*it, "min_log_luminance", s.min_log_luminance);
        read_float(*it, "max_log_luminance", s.max_log_luminance);
        read_float(*it, "low_percentile", s.low_percentile);
        read_float(*it, "high_percentile", s.high_percentile);
        read_float(*it, "highlight_weight", s.highlight_weight);
        read_float(*it, "middle_gray", s.middle_gray);
        read_float(*it, "min_exposure", s.min_exposure);
        read_float(*it, "max_exposure", s.max_exposure);
        read_float(*it, "speed_up", s.speed_up);
        read_float(*it, "speed_down", s.speed_down);
        s = validate_exposure(s);
    }
    if (const auto it = settings.find("tone_mapping"); it != settings.end() && it->is_object())
    {
        read_float(*it, "compensation_ev", out.tone_mapping.compensation_ev);
        out.tone_mapping = validate_tone_mapping(out.tone_mapping);
    }
    out.fog = decode_fog(settings.value("volumetric_fog", nlohmann::json::object()));
    decode_shadow_maps(settings.value("shadow_maps", nlohmann::json::object()), out.shadow_lod, out.shadow_page_budget,
                       out.shadow_atlas);
    if (const auto it = settings.find("ibl"); it != settings.end())
        out.ibl = decode_ibl(*it);
    if (const auto it = settings.find("pbr_surface"); it != settings.end() && it->is_object())
    {
        auto& s = out.surface;
        if (const auto flag = it->find("allow_double_sided"); flag != it->end() && flag->is_boolean())
            s.allow_double_sided = flag->get<bool>();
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
    const auto ae = validate_exposure(settings.auto_exposure);
    const auto surface = validated_pbr_surface(settings.surface);
    return {
        {"pbr_surface",
         {{"allow_double_sided", surface.allow_double_sided},
          {"specular_aa", surface.specular_aa},
          {"normal_variance_scale", surface.normal_variance_scale},
          {"mip_variance_scale", surface.mip_variance_scale}}},
        {"auto_exposure",
         {{"min_log_luminance", ae.min_log_luminance},
          {"max_log_luminance", ae.max_log_luminance},
          {"low_percentile", ae.low_percentile},
          {"high_percentile", ae.high_percentile},
          {"highlight_weight", ae.highlight_weight},
          {"middle_gray", ae.middle_gray},
          {"min_exposure", ae.min_exposure},
          {"max_exposure", ae.max_exposure},
          {"speed_up", ae.speed_up},
          {"speed_down", ae.speed_down}}},
        {"tone_mapping", {{"compensation_ev", validate_tone_mapping(settings.tone_mapping).compensation_ev}}},
        {"dithering", {{"enabled", settings.dithering.enabled}}},
        {"ibl", encode_ibl(settings.ibl)},
        {"atmosphere", serialize_atmosphere(settings.atmosphere)},
        {"volumetric_fog", encode_fog(settings.fog)},
        {"shadow_maps", encode_shadow_maps(settings.shadow_lod, settings.shadow_page_budget, settings.shadow_atlas)}};
}

} // namespace omega
