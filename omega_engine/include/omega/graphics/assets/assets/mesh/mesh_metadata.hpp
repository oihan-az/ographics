#ifndef OMEGA_GRAPHICS_ASSET_MESH_METADATA_HPP
#define OMEGA_GRAPHICS_ASSET_MESH_METADATA_HPP

#include <omega/mesh/mesh_asset.hpp>

#include <array>
#include <optional>
#include <cstdint>
#include <vector>
#include <stdexcept>

namespace omega
{
struct MeshBounds
{
    std::array<float, 3> minimum{};
    std::array<float, 3> maximum{};
};

struct MeshMetadata
{
    ogfx::VertexInputStateDesc vertex_input;
    uint32_t vertex_count = 0;
    uint32_t index_count = 0;
    uint64_t payload_bytes = 0;
    std::optional<MeshBounds> bounds;

    std::vector<uint64_t> vertex_stream_bytes;
    size_t region_count() const
    {
        return vertex_stream_bytes.size() + (index_count != 0 ? 1 : 0);
    }

    uint64_t region_size(size_t region) const
    {
        if (region < vertex_stream_bytes.size())
            return vertex_stream_bytes[region];

        if (region == vertex_stream_bytes.size() && index_count != 0)
        {
            return uint64_t(index_count) * sizeof(uint32_t);
        }

        throw std::out_of_range("Invalid mesh region");
    }

};

MeshMetadata describe_mesh(const MeshAsset&);
bool same_layout(const ogfx::VertexInputStateDesc&, const ogfx::VertexInputStateDesc&);
bool same_metadata(const MeshMetadata&, const MeshMetadata&);
std::optional<ogfx::VertexInputStateDesc> position_vertex_layout(const ogfx::VertexInputStateDesc& layout);

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_MESH_METADATA_HPP
