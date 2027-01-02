#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_TEXTURE_TABLE_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_TEXTURE_TABLE_HPP

#include <omega_graphics/assets/assets/material/resolved_material.hpp>
#include <ogfx/resource_set.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace omega
{

class GpuSceneTextureTable
{
    struct Identity
    {
        std::uintptr_t address;
        uint64_t version;

        bool operator==(const Identity&) const = default;
    };

  public:
    class BindingState
    {
        friend class GpuSceneTextureTable;

        std::vector<Identity> images;
        const ogfx::Sampler* sampler = nullptr;

      public:
        void reset()
        {
            images.clear();
            sampler = nullptr;
        }
    };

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

        if (m_entries.size() >= m_capacity)
            throw std::length_error("GPU scene texture descriptor capacity exceeded");

        const auto index = static_cast<uint32_t>(m_entries.size());

        m_entries.push_back(key);

        try
        {
            m_indices.emplace(key, index);
        }
        catch (...)
        {
            m_entries.pop_back();
            throw;
        }

        return index;
    }

    uint32_t size() const { return static_cast<uint32_t>(m_entries.size()); }

    void write_changes(ogfx::ResourceSet& set, BindingState& state, const ogfx::SamplerBinding& sampler) const
    {
        if (!sampler.sampler)
            throw std::invalid_argument("GPU scene texture sampler is missing");
        if (size() > set.variable_descriptor_count())
            throw std::length_error("GPU scene texture set is too small");

        ogfx::ResourceSetWriteInfo write{};
        if (state.sampler != sampler.sampler)
            write.samplers.push_back(sampler);

        for (uint32_t i = 0; i < size(); ++i)
        {
            const auto& entry = m_entries[i];
            if (i < state.images.size() && state.images[i] == entry.identity())
                continue;

            write.textures.push_back({m_binding, i, entry.view, ogfx::ImageState::ShaderRead});
        }

        // Reserve before writing so committing the successful update cannot allocate
        state.images.reserve(size());
        if (!write.samplers.empty() || !write.textures.empty())
            set.write(write);

        // Forget the inactive tail, even when shrinking requires no descriptor writes
        state.images.resize(size());
        for (const auto& image : write.textures)
            state.images[image.array_element] = m_entries[image.array_element].identity();

        state.sampler = sampler.sampler;
    }

    void clear()
    {
        m_indices.clear();
        m_entries.clear();
    }

  private:
    struct Key
    {
        const ogfx::ImageView* view;
        uint64_t version;

        Identity identity() const { return {reinterpret_cast<std::uintptr_t>(view), version}; }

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
    std::vector<Key> m_entries;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_TEXTURE_TABLE_HPP
