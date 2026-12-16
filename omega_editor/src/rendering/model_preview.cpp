#include <omega_editor/rendering/model_preview.hpp>

#include <omega/core/math/vector4.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/mesh/vertex.hpp>
#include <omega/model/model_system.hpp>
#include <omega/transform/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace omega_editor
{

namespace
{

bool extend_bounds(omega::MeshBounds& destination, const omega::MeshBounds& source, const omega::Matrix4& transform)
{
    // Transform every corner of the local-space AABB
    for (unsigned corner = 0; corner < 8; ++corner)
    {
        const omega::Vector4 position{corner & 1 ? source.maximum[0] : source.minimum[0],

                                      corner & 2 ? source.maximum[1] : source.minimum[1],

                                      corner & 4 ? source.maximum[2] : source.minimum[2],

                                      1.0f};

        const auto transformed = transform * position;

        for (size_t axis = 0; axis < 3; ++axis)
        {
            const float value = transformed[axis];

            if (!std::isfinite(value))
                return false;

            destination.minimum[axis] = std::min(destination.minimum[axis], value);

            destination.maximum[axis] = std::max(destination.maximum[axis], value);
        }
    }

    return true;
}

} // namespace

std::optional<ModelPreview> build_model_preview(const omega::LoadedModel& model,
                                                const omega::GraphicsAssetSystem& assets)
{
    ModelPreview result;

    result.bounds.minimum.fill(std::numeric_limits<float>::max());

    result.bounds.maximum.fill(std::numeric_limits<float>::lowest());

    struct PendingNode
    {
        uint32_t index;

        omega::Matrix4 parent_transform{1.0f};
    };

    std::vector<PendingNode> pending;

    std::vector<bool> visited(model.nodes.size(), false);

    for (auto root : model.root_nodes)
    {
        pending.push_back({root, omega::Matrix4{1.0f}});
    }

    const auto standard_layout = omega::standard_vertex_layout();

    size_t visited_count = 0;

    while (!pending.empty())
    {
        const auto entry = pending.back();

        pending.pop_back();

        if (entry.index >= model.nodes.size() || visited[entry.index])
        {
            return std::nullopt;
        }

        visited[entry.index] = true;

        ++visited_count;

        const auto& node = model.nodes[entry.index];

        const omega::Matrix4 world = entry.parent_transform * omega::mtx_transform(node.local_transform);

        for (const auto mesh_index : node.meshes)
        {
            if (mesh_index >= model.meshes.size())
                return std::nullopt;

            const auto& mesh = model.meshes[mesh_index];

            for (const auto& primitive : mesh.primitives)
            {
                const auto* metadata = assets.metadata(primitive.mesh);

                if (!metadata || !metadata->bounds || !metadata->vertex_count ||
                    !omega::same_layout(metadata->vertex_input, standard_layout) || !assets.get(primitive.material))
                {
                    return std::nullopt;
                }

                if (!extend_bounds(result.bounds, *metadata->bounds, world))
                {
                    return std::nullopt;
                }

                result.items.push_back({primitive.mesh, primitive.material, world});
            }
        }

        for (auto child : node.children)
        {
            pending.push_back({child, world});
        }
    }

    if (result.items.empty() || visited_count != model.nodes.size())
    {
        return std::nullopt;
    }

    return result;
}

} // namespace omega_editor
