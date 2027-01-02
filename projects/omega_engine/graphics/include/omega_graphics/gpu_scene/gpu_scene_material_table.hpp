#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_MATERIAL_TABLE_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_MATERIAL_TABLE_HPP

#include <omega/core/erased_handle.hpp>

#include <cstdint>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace omega
{

template <typename T> class GpuSceneMaterialTable
{
  public:
    template <typename TPack> uint32_t get_or_add(ErasedHandle id, TPack&& pack)
    {
        if (const auto it = m_indices.find(id); it != m_indices.end())
            return it->second;

        if (m_records.size() >= UINT32_MAX)
            throw std::length_error("GPU scene material index exhausted");

        const auto index = static_cast<uint32_t>(m_records.size());

        m_records.push_back(pack());

        try
        {
            m_indices.emplace(id, index);
        }
        catch (...)
        {
            m_records.pop_back();
            throw;
        }

        return index;
    }

    std::span<const T> records() const { return m_records; }

    void clear()
    {
        m_indices.clear();
        m_records.clear();
    }

  private:
    std::unordered_map<ErasedHandle, uint32_t, ErasedHandleHash> m_indices;

    std::vector<T> m_records;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_MATERIAL_TABLE_HPP
