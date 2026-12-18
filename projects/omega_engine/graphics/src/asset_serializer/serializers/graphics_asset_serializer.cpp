#include <omega_graphics/asset_serializer/serializers/graphics_asset_serializer.hpp>

namespace omega
{

const char* residency_policy_key(ResidencyPolicy policy)
{
    switch (policy)
    {
    case ResidencyPolicy::OnDemand:
        return "on_demand";
    case ResidencyPolicy::KeepMinimum:
        return "keep_minimum";
    case ResidencyPolicy::Pinned:
        return "pinned";
    }
    throw std::invalid_argument("Unknown asset residency policy");
}

ResidencyPolicy deserialize_residency_policy(const PersistentAssetDesc& desc)
{
    const auto value = desc.data.at("policy").get<std::string>();
    if (value == "on_demand")
        return ResidencyPolicy::OnDemand;
    if (value == "keep_minimum")
        return ResidencyPolicy::KeepMinimum;
    if (value == "pinned")
        return ResidencyPolicy::Pinned;
    throw std::invalid_argument("Unknown project asset residency policy");
}

} // namespace omega
