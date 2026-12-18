#ifndef OMEGA_GRAPHICS_ASSET_MATERIAL_BINDING_CACHE_HPP
#define OMEGA_GRAPHICS_ASSET_MATERIAL_BINDING_CACHE_HPP

#include <omega_graphics/assets/assets/material/resolved_material.hpp>
#include <omega_graphics/assets/lifetime/gpu_submission_tracker.hpp>

#include <ogfx/resource_set.hpp>
#include <ogfx/resource_set_layout.hpp>
#include <ogfx/resource_allocator.hpp>

#include <optional>
#include <unordered_map>

namespace omega
{

class MaterialBindingCache
{
    struct Key
    {
        const ogfx::ResourceSetLayout* layout = nullptr;
        const ogfx::Sampler* sampler = nullptr;
        std::optional<uint32_t> sampler_binding;
        std::vector<std::pair<const ogfx::ImageView*, uint64_t>> views;
        bool operator==(const Key&) const = default;
    };
    struct Hash
    {
        size_t operator()(const Key&) const noexcept;
    };

    struct Entry
    {
        ogfx::ResourceAllocator& allocator;
        ogfx::ResourceSet set;
        bool allocated = false;
        Entry(const ogfx::Device&, ogfx::ResourceAllocator&, const ogfx::ResourceSetLayout&);
        ~Entry();
    };

  public:
    MaterialBindingCache(const ogfx::Device& device, ogfx::ResourceAllocator& allocator)
        : m_device(device), m_allocator(allocator)
    {
    }

    MaterialBindingCache(const MaterialBindingCache&) = delete;
    MaterialBindingCache& operator=(const MaterialBindingCache&) = delete;

    static ogfx::ResourceSetLayoutDesc layout_desc(uint32_t texture_count,
                                                   std::optional<uint32_t> sampler_binding = {});
    const ogfx::ResourceSet* acquire(const ResolvedMaterial&, const ogfx::ResourceSetLayout&, AssetUsageContext&,
                                     const ogfx::Sampler* sampler = nullptr,
                                     std::optional<uint32_t> sampler_binding = {});
    void collect();

  private:
    const ogfx::Device& m_device;
    ogfx::ResourceAllocator& m_allocator;
    std::unordered_map<Key, std::weak_ptr<Entry>, Hash> m_entries;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_MATERIAL_BINDING_CACHE_HPP
