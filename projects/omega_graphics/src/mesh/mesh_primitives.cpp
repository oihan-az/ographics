#include <omega_graphics/mesh/mesh_primitives.hpp>
#include <omega_graphics/mesh/vertex.hpp>

#include <cmath>
#include <cstring>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace omega
{

MeshAsset create_sphere_mesh(float radius, uint32_t slices, uint32_t stacks)
{
    if (!std::isfinite(radius) || radius <= 0.0f || slices < 3 || stacks < 2)
        throw std::invalid_argument("Invalid sphere mesh parameters");

    constexpr float pi = std::numbers::pi_v<float>;

    const uint32_t stride = slices + 1;

    std::vector<Vertex> vertices;

    vertices.reserve(static_cast<size_t>(stride) * (stacks + 1));

    // Generate vertices
    for (uint32_t stack = 0; stack <= stacks; ++stack)
    {
        const float v = static_cast<float>(stack) / stacks;
        const float phi = v * pi;

        const float sin_phi = (stack == 0 || stack == stacks) ? 0.0f : std::sin(phi);

        const float cos_phi = std::cos(phi);

        for (uint32_t slice = 0; slice <= slices; ++slice)
        {
            const float u = static_cast<float>(slice) / slices;

            // Ensure both sides of the UV seam have identical geometry
            const float theta = slice == slices ? 0.0f : u * 2.0f * pi;

            const float sin_theta = std::sin(theta);
            const float cos_theta = std::cos(theta);

            Vertex vertex{};

            vertex.normal = {sin_phi * cos_theta, cos_phi, sin_phi * sin_theta};

            vertex.position = vertex.normal * radius;

            vertex.tangent = {-sin_theta, 0.0f, cos_theta};

            vertex.uv = {u, v};

            vertices.push_back(vertex);
        }
    }

    MeshAsset asset{};

    asset.vertex_input = standard_vertex_layout();
    asset.vertex_count = static_cast<uint32_t>(vertices.size());

    asset.vertex_data.emplace_back(vertices.size() * sizeof(Vertex));

    std::memcpy(asset.vertex_data[0].data(), vertices.data(), asset.vertex_data[0].size());

    // Generate indices
    asset.indices.reserve(static_cast<size_t>(6) * slices * (stacks - 1));

    for (uint32_t stack = 0; stack < stacks; ++stack)
    {
        for (uint32_t slice = 0; slice < slices; ++slice)
        {
            const uint32_t a = stack * stride + slice;
            const uint32_t b = a + 1;
            const uint32_t c = a + stride;
            const uint32_t d = c + 1;

            // Skip degenerate triangles at the north pole
            if (stack != 0)
            {
                asset.indices.push_back(a);
                asset.indices.push_back(b);
                asset.indices.push_back(c);
            }

            // Skip degenerate triangles at the south pole
            if (stack != stacks - 1)
            {
                asset.indices.push_back(b);
                asset.indices.push_back(d);
                asset.indices.push_back(c);
            }
        }
    }

    return asset;
}

} // namespace omega
