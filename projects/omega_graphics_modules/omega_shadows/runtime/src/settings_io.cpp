#include <omega_shadows/settings_io.hpp>
#include <nlohmann/json.hpp>
#include <limits>
#include <stdexcept>

namespace omega
{
using Json = nlohmann::json;
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ShadowLodSettings, enabled, min_resolution, resolution_scale,
                                                upgrade_threshold, downgrade_threshold, downgrade_delay_frames,
                                                culling_enabled, cull_threshold, restore_threshold, cull_delay_frames)

namespace
{
uint32_t read_count(const Json& value)
{
    if (!value.is_number_integer() || value < 1 || value > std::numeric_limits<uint32_t>::max())
        throw std::invalid_argument("Invalid shadow atlas integer");
    return value.get<uint32_t>();
}
} // namespace

void decode_shadow_maps(const Json& shadow, ShadowLodSettings& lod, std::optional<uint32_t>& budget_out,
                        ShadowAtlasSettings& atlas)
{
    lod = shadow.value("lod", lod);
    if (const auto it = shadow.find("atlas"); it != shadow.end())
    {
        if (!it->is_object())
            throw std::invalid_argument("Expected a shadow atlas object");
        const auto read = [&](const char* name, uint32_t& field)
        {
            if (const auto value = it->find(name); value != it->end())
                field = read_count(*value);
        };
        read("resolution", atlas.resolution);
        read("max_atlases", atlas.max_atlases);
        read("min_tile_resolution", atlas.min_tile_resolution);
        read("max_tile_resolution", atlas.max_tile_resolution);
        if (!it->contains("max_tile_resolution") && atlas.max_tile_resolution > atlas.resolution)
            atlas.max_tile_resolution = atlas.resolution;
        if (!atlas.valid())
            throw std::invalid_argument("Invalid shadow atlas dimensions");
    }
    if (const auto budget = shadow.find("page_budget"); budget != shadow.end())
    {
        const auto count = read_count(*budget);
        if (count > atlas.max_atlases)
            throw std::invalid_argument("Invalid shadow atlas page budget");
        budget_out = count;
    }
}

Json encode_shadow_maps(const ShadowLodSettings& lod, std::optional<uint32_t> budget, const ShadowAtlasSettings& atlas)
{
    Json shadow = {{"lod", lod},
                   {"atlas",
                    {{"resolution", atlas.resolution},
                     {"max_atlases", atlas.max_atlases},
                     {"min_tile_resolution", atlas.min_tile_resolution},
                     {"max_tile_resolution", atlas.max_tile_resolution}}}};
    if (budget)
        shadow["page_budget"] = *budget;
    return shadow;
}

} // namespace omega
