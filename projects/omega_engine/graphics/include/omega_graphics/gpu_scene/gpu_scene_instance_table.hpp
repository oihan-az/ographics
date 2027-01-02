#ifndef OMEGA_GRAPHICS_GPU_SCENE_INSTANCE_TABLE_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_INSTANCE_TABLE_HPP

#include <omega_graphics/gpu_scene/gpu_instance.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_geometry_table.hpp>

#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace omega
{

struct GpuSceneDraw
{
    uint32_t instance_index;
    uint32_t layout_index;
    const GpuMeshDrawData* mesh;
};

class GpuSceneInstanceTable
{
  public:
    [[nodiscard]] GpuSceneDraw add(const Matrix4& model, const GpuSceneGeometryTable::Entry& geometry,
                                   uint32_t material_reference_index)
    {
        if (!geometry.draw || geometry.geometry_index == UINT32_MAX || material_reference_index == UINT32_MAX)
        {
            throw std::invalid_argument("Invalid GPU scene instance");
        }

        if (m_records.size() >= UINT32_MAX)
            throw std::length_error("GPU scene instance index exhausted");

        const auto index = static_cast<uint32_t>(m_records.size());

        m_records.push_back(GpuInstance{model, geometry.geometry_index, material_reference_index});

        return {index, geometry.layout_index, geometry.draw};
    }

    std::span<const GpuInstance> records() const { return m_records; }

    void clear() { m_records.clear(); }

  private:
    std::vector<GpuInstance> m_records;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_INSTANCE_TABLE_HPP
