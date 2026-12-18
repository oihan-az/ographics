#include <omega_graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega_graphics/assets/core/checked_size.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace omega
{

using asset_detail::add;
using asset_detail::mul;

MeshMetadata describe_mesh(const MeshAsset& asset)
{
    if (!validate_mesh_asset(asset) || asset.vertex_input.bindings.empty() ||
        asset.indices.size() > std::numeric_limits<uint32_t>::max())
        throw std::invalid_argument("Invalid mesh payload");

    MeshMetadata result{asset.vertex_input, asset.vertex_count, static_cast<uint32_t>(asset.indices.size()), 0, {}};
    result.payload_bytes = mul(asset.indices.size(), sizeof(uint32_t));
    for (const auto& stream : asset.vertex_data)
    {
        result.vertex_stream_bytes.push_back(stream.size());
        result.payload_bytes = add(result.payload_bytes, stream.size());
    }

    // Current standard vertex layout uses location zero for position. For
    // arbitrary layouts, bounds may be supplied by the importer instead
    for (const auto& attr : asset.vertex_input.attributes)
    {
        if (attr.location != 0 || attr.format != ogfx::Format::RGB32_FLOAT)
            continue;

        for (size_t i = 0; i < asset.vertex_input.bindings.size(); ++i)
        {
            const auto& binding = asset.vertex_input.bindings[i];
            if (binding.binding != attr.binding)
                continue;

            MeshBounds bounds;
            bounds.minimum.fill(std::numeric_limits<float>::max());
            bounds.maximum.fill(std::numeric_limits<float>::lowest());
            for (uint32_t v = 0; v < asset.vertex_count; ++v)
            {
                std::array<float, 3> pos;
                std::memcpy(pos.data(), asset.vertex_data[i].data() + size_t(v) * binding.stride + attr.offset,
                            sizeof(pos));
                for (size_t axis = 0; axis < 3; ++axis)
                {
                    if (!std::isfinite(pos[axis]))
                        throw std::invalid_argument("Nonfinite mesh position");

                    bounds.minimum[axis] = std::min(bounds.minimum[axis], pos[axis]);
                    bounds.maximum[axis] = std::max(bounds.maximum[axis], pos[axis]);
                }
            }
            result.bounds = bounds;
            return result;
        }
    }

    return result;
}

bool same_layout(const ogfx::VertexInputStateDesc& a, const ogfx::VertexInputStateDesc& b)
{
    if (a.bindings.size() != b.bindings.size() || a.attributes.size() != b.attributes.size())
        return false;

    for (size_t i = 0; i < a.bindings.size(); ++i)
    {
        const auto& x = a.bindings[i];
        const auto& y = b.bindings[i];
        if (x.binding != y.binding || x.stride != y.stride || x.input_rate != y.input_rate)
            return false;
    }
    for (size_t i = 0; i < a.attributes.size(); ++i)
    {
        const auto& x = a.attributes[i];
        const auto& y = b.attributes[i];
        if (x.binding != y.binding || x.location != y.location || x.format != y.format || x.offset != y.offset)
            return false;
    }
    return true;
}

bool same_metadata(const MeshMetadata& a, const MeshMetadata& b)
{
    return a.vertex_count == b.vertex_count && a.index_count == b.index_count && a.payload_bytes == b.payload_bytes &&
           a.vertex_stream_bytes == b.vertex_stream_bytes && same_layout(a.vertex_input, b.vertex_input);
}

std::optional<ogfx::VertexInputStateDesc> position_vertex_layout(const ogfx::VertexInputStateDesc& layout)
{
    const auto attribute =
        std::find_if(layout.attributes.begin(), layout.attributes.end(),
                     [](const ogfx::VertexAttributeDesc& attribute) { return attribute.location == 0; });

    if (attribute == layout.attributes.end())
        return std::nullopt;

    // Supported local-space position representations
    if (attribute->format != ogfx::Format::RGB32_FLOAT && attribute->format != ogfx::Format::RGBA32_FLOAT)
    {
        return std::nullopt;
    }

    const auto binding =
        std::find_if(layout.bindings.begin(), layout.bindings.end(),
                     [&](const ogfx::VertexBindingDesc& binding) { return binding.binding == attribute->binding; });

    if (binding == layout.bindings.end() || binding->input_rate != ogfx::VertexInputRate::Vertex)
    {
        return std::nullopt;
    }

    ogfx::VertexInputStateDesc result{};

    result.bindings.push_back(*binding);
    result.attributes.push_back(*attribute);

    return result;
}

} // namespace omega
