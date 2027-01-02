#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_TEXTURE_TABLE_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_TEXTURE_TABLE_HPP

#include <omega_graphics/assets/assets/material/resolved_material.hpp>
#include <ogfx/resource_set.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <unordered_map>

namespace omega
{

class GpuSceneTextureTable
{
  public:
    GpuSceneTextureTable(uint32_t binding, uint32_t capacity) : m_binding(binding), m_capacity(capacity) {}

    uint32_t index_for(const ResolvedTexture& texture)
    {
        if (!texture.requested.is_valid())
            return UINT32_MAX;

        if (!texture.view || !texture.view->view)
            throw std::invalid_argument("Assigned GPU scene texture has no resolved image view");

        const Key key{texture.view->view, texture.view->version};

        if (const auto it = m_indices.find(key); it != m_indices.end())
            return it->second;

        if (m_write.textures.size() >= m_capacity)
            throw std::length_error("GPU scene texture descriptor capacity exceeded");

        const auto index = static_cast<uint32_t>(m_write.textures.size());

        m_write.textures.push_back({m_binding, index, key.view, ogfx::ImageState::ShaderRead});

        try
        {
            m_indices.emplace(key, index);
        }
        catch (...)
        {
            m_write.textures.pop_back();
            throw;
        }

        return index;
    }

    uint32_t size() const { return static_cast<uint32_t>(m_write.textures.size()); }

    const ogfx::ResourceSetWriteInfo& write_info() const { return m_write; }

    void clear()
    {
        m_indices.clear();
        m_write.textures.clear();
    }

  private:
    struct Key
    {
        const ogfx::ImageView* view;
        uint64_t version;

        bool operator==(const Key&) const = default;
    };

    struct Hash
    {
        std::size_t operator()(const Key& key) const noexcept
        {
            return std::hash<const ogfx::ImageView*>{}(key.view) ^ (std::hash<uint64_t>{}(key.version) << 1);
        }
    };

    uint32_t m_binding;
    uint32_t m_capacity;

    std::unordered_map<Key, uint32_t, Hash> m_indices;
    ogfx::ResourceSetWriteInfo m_write;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_TEXTURE_TABLE_HPP
