#ifndef OMEGA_GRAPHICS_MESH_DRAW_HPP
#define OMEGA_GRAPHICS_MESH_DRAW_HPP

#include <omega_graphics/assets/assets/mesh/gpu_mesh_representation.hpp>
#include <ogfx/command_buffer.hpp>

#include <optional>

namespace omega
{

inline bool bind_mesh_pages(ogfx::CommandBuffer& cmd, const GpuMeshDrawData& mesh,
                            std::optional<uint32_t> only_binding = std::nullopt)
{
    if (!mesh.is_valid())
        return false;

    bool bound = false;

    for (const auto& stream : mesh.vertex_bindings)
    {
        if (only_binding && stream.binding != *only_binding)
            continue;

        cmd.bind_vertex_buffer(stream);
        bound = true;
    }

    if (!bound)
        return false;

    if (mesh.geometry.is_indexed())
        cmd.bind_index_buffer({mesh.index_buffer, 0, mesh.index_type});

    return true;
}

inline ogfx::DrawIndexedInfo indexed_draw_arguments(const GpuGeometry& geometry)
{
    ogfx::DrawIndexedInfo draw{};

    draw.index_count = geometry.index_count;
    draw.first_index = geometry.first_index;
    draw.vertex_offset = static_cast<int32_t>(geometry.first_vertex);

    return draw;
}

inline ogfx::DrawInfo draw_arguments(const GpuGeometry& geometry)
{
    ogfx::DrawInfo draw{};

    draw.vertex_count = geometry.vertex_count;
    draw.first_vertex = geometry.first_vertex;

    return draw;
}

inline void draw_mesh(ogfx::CommandBuffer& cmd, const GpuMeshDrawData& mesh,
                      std::optional<uint32_t> only_binding = std::nullopt)
{
    if (!bind_mesh_pages(cmd, mesh, only_binding))
        return;

    if (mesh.geometry.is_indexed())
        cmd.draw_indexed(indexed_draw_arguments(mesh.geometry));
    else
        cmd.draw(draw_arguments(mesh.geometry));
}

} // namespace omega

#endif // OMEGA_GRAPHICS_MESH_DRAW_HPP
