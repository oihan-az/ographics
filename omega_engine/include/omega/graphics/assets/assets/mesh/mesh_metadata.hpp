#ifndef OMEGA_GRAPHICS_ASSET_MESH_METADATA_HPP
#define OMEGA_GRAPHICS_ASSET_MESH_METADATA_HPP

#include <omega/mesh/mesh_asset.hpp>

#include <array>
#include <optional>
#include <cstdint>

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
};

MeshMetadata describe_mesh(const MeshAsset&);
bool same_layout(const ogfx::VertexInputStateDesc&, const ogfx::VertexInputStateDesc&);
bool same_metadata(const MeshMetadata&, const MeshMetadata&);

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_MESH_METADATA_HPP
