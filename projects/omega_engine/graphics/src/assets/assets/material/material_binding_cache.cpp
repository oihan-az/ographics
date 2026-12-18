#include <omega_graphics/assets/assets/material/material_binding_cache.hpp>

#include <stdexcept>

namespace omega
{

namespace
{

void combine(size_t& seed, size_t value)
{
    seed ^= value + 0x9e3779b9u + (seed << 6) + (seed >> 2);
}

} // namespace

size_t MaterialBindingCache::Hash::operator()(const Key& k) const noexcept
{
    size_t result = std::hash<const void*>{}(k.layout);
    combine(result, std::hash<const void*>{}(k.sampler));
    combine(result, k.sampler_binding ? std::hash<uint32_t>{}(*k.sampler_binding) : 0);
    for (const auto& [view, version] : k.views)
    {
        combine(result, std::hash<const void*>{}(view));
        combine(result, std::hash<uint64_t>{}(version));
    }
    return result;
}

MaterialBindingCache::Entry::Entry(const ogfx::Device& device, ogfx::ResourceAllocator& a,
                                   const ogfx::ResourceSetLayout& layout)
    : allocator(a), set(device, ogfx::ResourceSetDesc{&layout})
{
    set.allocate(allocator);
    allocated = true;
}

MaterialBindingCache::Entry::~Entry()
{
    if (allocated)
        set.free(allocator);
}

ogfx::ResourceSetLayoutDesc MaterialBindingCache::layout_desc(uint32_t count, std::optional<uint32_t> sampler)
{
    if (sampler && *sampler != count)
        throw std::invalid_argument("Material layout requires dense bindings");

    ogfx::ResourceSetLayoutDesc desc;
    for (uint32_t i = 0; i < count; ++i)
        desc.bindings.push_back({i, ogfx::ResourceType::SampledTexture, 1, ogfx::ShaderStageFlags::Fragment});

    if (sampler)
        desc.bindings.push_back({*sampler, ogfx::ResourceType::Sampler, 1, ogfx::ShaderStageFlags::Fragment});

    return desc;
}

const ogfx::ResourceSet* MaterialBindingCache::acquire(const ResolvedMaterial& material,
                                                       const ogfx::ResourceSetLayout& layout, AssetUsageContext& ctx,
                                                       const ogfx::Sampler* sampler,
                                                       std::optional<uint32_t> sampler_binding)
{
    if (!material.usable() || (sampler_binding.has_value() != (sampler != nullptr)))
        return nullptr;

    if (sampler_binding && *sampler_binding != material.textures.size())
        return nullptr;

    if (layout.bindings().size() != material.textures.size() + (sampler_binding ? 1 : 0))
        return nullptr;

    Key key;
    key.layout = &layout;
    key.sampler = sampler;
    key.sampler_binding = sampler_binding;
    ogfx::ResourceSetWriteInfo write;
    for (uint32_t i = 0; i < material.textures.size(); ++i)
    {
        auto* view = material.textures[i].view;
        if (!view || !view->view || layout.bindings()[i].binding != i ||
            layout.bindings()[i].type != ogfx::ResourceType::SampledTexture)
            return nullptr;

        key.views.emplace_back(view->view, view->version);
        write.textures.push_back({i, 0, view->view, ogfx::ImageState::ShaderRead});
    }

    if (sampler_binding)
    {
        if (layout.bindings()[*sampler_binding].type != ogfx::ResourceType::Sampler)
            return nullptr;

        write.samplers.push_back({*sampler_binding, 0, sampler});
    }

    auto& weak = m_entries[key];
    auto entry = weak.lock();
    if (!entry)
    {
        entry = std::make_shared<Entry>(m_device, m_allocator, layout);
        entry->set.write(write);
        weak = entry;
    }

    ctx.protect(entry);
    return &entry->set;
}

void MaterialBindingCache::collect()
{
    std::erase_if(m_entries, [](const auto& pair) { return pair.second.expired(); });
}

} // namespace omega
