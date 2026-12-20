#ifndef OMEGA_GRAPHICS_ASSET_INFO_HPP
#define OMEGA_GRAPHICS_ASSET_INFO_HPP

#include <omega/core/erased_handle.hpp>
#include <omega_graphics/assets/residency/asset_request.hpp>

#include <string>
#include <cstdint>
#include <array>

namespace omega
{

enum class AssetJobState
{
    Idle,
    Queued,
    Loading,
    Uploading,
    Failed
};

struct AssetOptions
{
    std::string name;
    ResidencyPolicy policy = ResidencyPolicy::OnDemand;
};

enum class AssetReferenceKind : uint8_t
{
    External,
    Component,
    Dependency,

    Count
};

struct AssetInfo
{
    ErasedHandle id;
    AssetOptions options;

    uint64_t revision = 1;
    uint64_t representation_version = 0;
    uint32_t references = 0;
    std::array<uint32_t, static_cast<size_t>(AssetReferenceKind::Count)> references_by_kind{};
    uint32_t reference_count(AssetReferenceKind kind) const { return references_by_kind[static_cast<size_t>(kind)]; }

    bool cpu_resident = false;
    bool gpu_resident = false;
    bool reloadable = false;

    uint64_t cpu_bytes = 0;
    uint64_t gpu_bytes = 0;

    AssetJobState cpu_job = AssetJobState::Idle;
    AssetJobState gpu_job = AssetJobState::Idle;

    std::string error;
    bool listed = true;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_INFO_HPP
