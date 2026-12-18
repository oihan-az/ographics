#ifndef OMEGA_GRAPHICS_ASSET_ACQUISITION_HPP
#define OMEGA_GRAPHICS_ASSET_ACQUISITION_HPP

#include <memory>

namespace omega
{

enum class AssetAvailability
{
    Ready,
    Degraded,
    Fallback,
    Pending,
    Failed,
    Invalid
};

template <typename T> struct AssetAcquisition
{
    AssetAvailability availability = AssetAvailability::Invalid;
    const T* view = nullptr;
    explicit operator bool() const noexcept { return view != nullptr; }
};

template <typename T> struct AssetCpuAcquisition
{
    AssetAvailability availability = AssetAvailability::Invalid;
    std::shared_ptr<const T> payload;
    explicit operator bool() const noexcept { return bool(payload); }
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_ACQUISITION_HPP
