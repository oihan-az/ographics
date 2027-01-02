#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_GEOMETRY_TABLE_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_GEOMETRY_TABLE_HPP

#include <omega_graphics/assets/assets/mesh/gpu_mesh_representation.hpp>
#include <omega_graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega_graphics/mesh/mesh_handle.hpp>

#include <cstdint>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace omega
{

class GpuSceneGeometryTable
{
  public:
    struct Source
    {
        const GpuMeshDrawData* draw = nullptr;
        const ogfx::VertexInputStateDesc* layout = nullptr;
    };

    struct Entry
    {
        uint32_t geometry_index;
        uint32_t layout_index;
        const GpuMeshDrawData* draw;
    };

    template <typename TAcquire> const Entry* resolve(MeshHandle mesh, TAcquire&& acquire)
    {
        if (!mesh.is_valid())
            return nullptr;

        if (const auto it = m_entries.find(mesh); it != m_entries.end())
        {
            return it->second.draw ? &it->second : nullptr;
        }

        const auto result = acquire(mesh);
        if (!result.draw || !result.layout || !result.draw->is_valid())
        {
            // Retry unavailable meshes on the next preparation
            m_entries.emplace(mesh, Entry{UINT32_MAX, UINT32_MAX, nullptr});
            return nullptr;
        }

        if (m_records.size() >= UINT32_MAX)
            throw std::length_error("GPU scene geometry index exhausted");

        const auto index = static_cast<uint32_t>(m_records.size());

        const auto layout = intern_layout(*result.layout);
        m_records.push_back(result.draw->geometry);

        try
        {
            return &m_entries.emplace(mesh, Entry{index, layout, result.draw}).first->second;
        }
        catch (...)
        {
            m_records.pop_back();
            throw;
        }
    }

    std::span<const GpuGeometry> records() const { return m_records; }

    const ogfx::VertexInputStateDesc& layout(uint32_t index) const { return m_layouts.at(index); }

    void clear()
    {
        m_entries.clear();
        m_records.clear();
        m_layouts.clear();
    }

  private:
    std::unordered_map<MeshHandle, Entry, MeshHandleHash> m_entries;
    std::vector<GpuGeometry> m_records;
    std::vector<ogfx::VertexInputStateDesc> m_layouts;

    uint32_t intern_layout(const ogfx::VertexInputStateDesc& input)
    {
        for (uint32_t i = 0; i < m_layouts.size(); ++i)
        {
            if (same_layout(m_layouts[i], input))
                return i;
        }

        const auto index = static_cast<uint32_t>(m_layouts.size());

        m_layouts.push_back(input);

        return index;
    }
};

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_GEOMETRY_TABLE_HPP
