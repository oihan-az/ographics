#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
struct AutoExposureSettings
{
    float min_log_luminance = -12.0f;
    float max_log_luminance = 12.0f;

    float low_percentile = 0.40f;
    float high_percentile = 0.98f;
    float highlight_weight = 1.0f;

    float middle_gray = 0.18f;
    float min_exposure = 0.03f;
    float max_exposure = 12.0f;

    float speed_up = 1.5f;
    float speed_down = 0.5f;
};

struct ToneMappingSettings
{
    float compensation_ev = 0.f;
};

inline AutoExposureSettings validate_exposure(AutoExposureSettings s)
{
    const AutoExposureSettings defaults{};
    const auto limit = [](float x, float fallback, float lo, float hi)
    {
        return std::clamp(std::isfinite(x) ? x : fallback, lo, hi);
    };
    s.min_log_luminance = limit(s.min_log_luminance, defaults.min_log_luminance, -20.f, 19.9f);
    s.max_log_luminance = limit(s.max_log_luminance, defaults.max_log_luminance, s.min_log_luminance + 0.1f, 20.f);
    s.low_percentile = limit(s.low_percentile, defaults.low_percentile, 0.f, 0.999f);
    s.high_percentile = limit(s.high_percentile, defaults.high_percentile, s.low_percentile + 0.001f, 1.f);
    s.highlight_weight = limit(s.highlight_weight, defaults.highlight_weight, 0.f, 2.f);
    s.middle_gray = limit(s.middle_gray, defaults.middle_gray, 0.001f, 1.f);
    s.min_exposure = limit(s.min_exposure, defaults.min_exposure, 0.001f, 1024.f);
    s.max_exposure = limit(s.max_exposure, defaults.max_exposure, s.min_exposure, 1024.f);
    s.speed_up = limit(s.speed_up, defaults.speed_up, 0.f, 20.f);
    s.speed_down = limit(s.speed_down, defaults.speed_down, 0.f, 20.f);
    return s;
}

inline ToneMappingSettings validate_tone_mapping(ToneMappingSettings s)
{
    s.compensation_ev = std::isfinite(s.compensation_ev) ? std::clamp(s.compensation_ev, -16.f, 16.f) : 0.f;
    return s;
}
} // namespace omega
