#ifndef OMEGA_GRAPHICS_ASSET_REQUEST_HPP
#define OMEGA_GRAPHICS_ASSET_REQUEST_HPP

namespace omega
{

enum class ResidencyPolicy
{
    OnDemand,
    KeepMinimum,
    Pinned
};
enum class AssetPriority
{
    Background,
    Normal,
    Interactive,
    High,
    Critical
};
struct AssetRequest
{
    AssetPriority priority = AssetPriority::Normal;
    bool allow_fallback = true;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_REQUEST_HPP
