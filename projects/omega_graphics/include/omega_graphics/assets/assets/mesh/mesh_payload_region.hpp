#ifndef OMEGA_GRAPHICS_ASSET_MESH_PAYLOAD_REGION_HPP
#define OMEGA_GRAPHICS_ASSET_MESH_PAYLOAD_REGION_HPP

#include <omega_graphics/mesh/mesh_asset.hpp>

#include <span>
#include <stdexcept>

namespace omega::asset_detail
{

inline std::span<const std::byte> payload_region(const MeshAsset& asset, size_t region)
{
    if (region < asset.vertex_data.size())
        return asset.vertex_data[region];

    if (region == asset.vertex_data.size() && !asset.indices.empty())
    {
        return std::as_bytes(std::span(asset.indices));
    }

    throw std::out_of_range("Invalid mesh region");
}

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_MESH_PAYLOAD_REGION_HPP
