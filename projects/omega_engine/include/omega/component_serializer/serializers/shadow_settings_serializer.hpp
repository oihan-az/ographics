#ifndef OMEGA_SHADOW_SETTINGS_SERIALIZER_HPP
#define OMEGA_SHADOW_SETTINGS_SERIALIZER_HPP

#include <nlohmann/json.hpp>

namespace omega
{

struct ShadowMapSettings;
struct ShadowCompare;
struct ShadowFilter;

nlohmann::json serialize_shadow_settings(const ShadowMapSettings& map, const ShadowCompare& compare,
                                         const ShadowFilter& filter);
void deserialize_shadow_settings(const nlohmann::json& data, ShadowMapSettings& map, ShadowCompare& compare,
                                 ShadowFilter& filter);

} // namespace omega

#endif // OMEGA_SHADOW_SETTINGS_SERIALIZER_HPP
