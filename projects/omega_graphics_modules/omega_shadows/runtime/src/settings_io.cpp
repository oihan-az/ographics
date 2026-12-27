#include <omega_shadows/settings_io.hpp>
#include <nlohmann/json.hpp>
#include <omega_shadows/shadows/atlas/shadow_atlas.hpp>
#include <stdexcept>

namespace omega
{
using Json = nlohmann::json;
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ShadowLodSettings, enabled, min_resolution, resolution_scale,
                                                upgrade_threshold, downgrade_threshold, downgrade_delay_frames,
                                                culling_enabled, cull_threshold, restore_threshold, cull_delay_frames)

void decode_shadow_maps(const Json& shadow, ShadowLodSettings& lod, std::optional<uint32_t>& budget_out)
{
    lod = shadow.value("lod", lod);
    if (const auto budget = shadow.find("page_budget"); budget != shadow.end())
    {
        if (!budget->is_number_integer() || *budget < 1 || *budget > ShadowAtlasSettings{}.max_atlases)
            throw std::invalid_argument("Invalid shadow atlas page budget");
        budget_out = budget->get<uint32_t>();
    }
}

Json encode_shadow_maps(const ShadowLodSettings& lod, std::optional<uint32_t> budget)
{
    Json shadow = {{"lod", lod}};
    if (budget)
        shadow["page_budget"] = *budget;

    return shadow;
}

} // namespace omega
