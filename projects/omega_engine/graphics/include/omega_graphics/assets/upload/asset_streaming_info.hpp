#ifndef OMEGA_GRAPHICS_ASSET_STRAMING_INFO_HPP
#define OMEGA_GRAPHICS_ASSET_STRAMING_INFO_HPP

#include <cstdint>

namespace omega
{

struct AssetStreamingInfo
{
    uint64_t payload_bytes = 0;

    uint64_t submitted_bytes = 0;

    uint64_t read_ahead_bytes = 0;

    uint64_t ready_bytes = 0;

    uint64_t destination_bytes = 0;

    bool range_readable = false;

    bool has_destination = false;

    bool submission_pending = false;

    bool resident = false;

    uint64_t remaining_bytes() const { return payload_bytes > submitted_bytes ? payload_bytes - submitted_bytes : 0; }

    uint64_t pending_read_bytes() const { return read_ahead_bytes > ready_bytes ? read_ahead_bytes - ready_bytes : 0; }

    float progress() const
    {
        if (resident)
            return 1.0f;

        if (!payload_bytes)
            return 0.0f;

        return static_cast<float>(static_cast<double>(submitted_bytes) / static_cast<double>(payload_bytes));
    }
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_STRAMING_INFO_HPP
