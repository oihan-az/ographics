#ifndef OMEGA_GPU_MATERIAL_STORAGE_TPP
#define OMEGA_GPU_MATERIAL_STORAGE_TPP

#include <orendergraph/render_graph.hpp>

#include <algorithm>
#include <cassert>
#include <type_traits>

namespace omega
{

template <typename T>
GpuMaterialStorage<T>::GpuMaterialStorage(const MaterialSystem& materials,
                                          const MaterialUsageSystem& usage,
                                          GpuTextureSystem& textures,
                                          TextureHandle missing_texture)
    : m_materials(materials), m_usage(usage),
      m_textures(textures), m_missing_texture(missing_texture)
{
    create_layout();
}

template <typename T>
GpuMaterialStorage<T>::~GpuMaterialStorage()
{
    clear();
}

template <typename T>
void GpuMaterialStorage<T>::create_layout()
{
    using Traits = GpuMaterialTraits<T>;

    static_assert(Traits::texture_count == std::tuple_size_v<TextureArray>);

    for (uint32_t binding = 0; binding < Traits::texture_count; ++binding)
    {
        ogfx::ResourceBindingDesc desc{};
        desc.binding = binding;
        desc.type = ogfx::ResourceType::SampledTexture;
        desc.stages = ogfx::ShaderStageFlags::Fragment;

        m_layout_desc.bindings.push_back(desc);
    }

    if constexpr (Traits::sampler_binding.has_value())
    {
        static_assert(*Traits::sampler_binding >= Traits::texture_count);

        ogfx::ResourceBindingDesc desc{};
        desc.binding = *Traits::sampler_binding;
        desc.type = ogfx::ResourceType::Sampler;
        desc.stages = ogfx::ShaderStageFlags::Fragment;

        m_layout_desc.bindings.push_back(desc);
    }
}

template <typename T>
void GpuMaterialStorage<T>::initialize(orendergraph::RenderGraph& rg,
                                       const ogfx::ResourceSetLayout& layout,
                                       uint32_t frame_count)
{
    assert(m_frames.empty());

    m_frames.resize(frame_count);

    for (FrameResources& frame : m_frames)
    {
        frame.resource_sets = std::make_unique<Cache>(
            rg.device(), rg.get_resource_allocator(), layout);
    }
}

template <typename T>
typename GpuMaterialStorage<T>::TextureArray GpuMaterialStorage<T>::get_textures(const T& material) const
{
    TextureArray textures = MaterialTraits<T>::textures(material);

    for (TextureHandle& texture : textures)
    {
        if (!texture.is_valid())
            texture = m_missing_texture;
    }

    return textures;
}

template <typename T>
bool GpuMaterialStorage<T>::acquire_textures(const TextureArray& textures)
{
    for (auto it = textures.begin(); it != textures.end(); ++it)
    {
        // Acquire each unique texture only once
        if (std::find(textures.begin(), it, *it) != it)
            continue;

        if (m_textures.acquire(*it))
            continue;

        // Roll back previously acquired references
        for (auto acquired = textures.begin(); acquired != it; ++acquired)
        {
            if (std::find(textures.begin(), acquired, *acquired) == acquired)
                m_textures.release(*acquired);
        }

        return false;
    }

    return true;
}

template <typename T>
void GpuMaterialStorage<T>::release_textures(const TextureArray& textures)
{
    for (auto it = textures.begin(); it != textures.end(); ++it)
    {
        if (std::find(textures.begin(), it, *it) != it)
            continue;

        m_textures.release(*it);
    }
}

template <typename T>
void GpuMaterialStorage<T>::release_entry(FrameResources& frame, Handle handle, MaterialEntry& entry)
{
    if (entry.resource_set_acquired)
    {
        frame.resource_sets->release(handle);
        entry.resource_set_acquired = false;
    }

    release_views(entry);

    if (entry.textures_acquired)
    {
        release_textures(entry.textures);
        entry.textures_acquired = false;
    }

    entry.ready = false;
}

template <typename T>
void GpuMaterialStorage<T>::synchronize_active_materials(FrameResources& frame)
{
    const auto& active = m_usage.active_materials<T>();

    // Remove inactive or destroyed materials
    for (auto it = frame.materials.begin(); it != frame.materials.end();)
    {
        const Handle handle = it->first;

        if (active.contains(handle) && m_materials.has(handle))
        {
            ++it;
            continue;
        }

        release_entry(frame, handle, it->second);
        frame.pending.erase(handle);

        it = frame.materials.erase(it);
    }

    // Add new materials and detect texture modifications
    for (Handle handle : active)
    {
        const T* material = m_materials.get(handle);
        if (!material)
            continue;

        const TextureArray textures = get_textures(*material);

        auto [it, inserted] = frame.materials.try_emplace(handle);

        MaterialEntry& entry = it->second;

        if (inserted)
        {
            entry.textures = textures;
            frame.pending.insert(handle);

            continue;
        }

        // Scalar-only material changes do not affect descriptor sets
        if (entry.textures == textures)
            continue;

        release_entry(frame, handle, entry);

        entry.textures = textures;

        frame.pending.insert(handle);
    }
}

template <typename T>
bool GpuMaterialStorage<T>::acquire_views(MaterialEntry& entry)
{
    bool all_acquired = true;

    for (size_t i = 0; i < entry.textures.size(); ++i)
    {
        if (entry.views[i].is_valid())
            continue;

        const TextureHandle texture = entry.textures[i];

        const ogfx::Image* image = m_textures.get_image(texture);

        if (!image)
        {
            all_acquired = false;
            continue;
        }

        TextureViewDesc desc{};
        desc.mip_level_count = image->mip_levels();

        entry.views[i] = m_textures.acquire_view(texture, desc);

        if (!entry.views[i].is_valid())
            all_acquired = false;
    }

    return all_acquired;
}

template <typename T>
void GpuMaterialStorage<T>::release_views(MaterialEntry& entry)
{
    for (TextureViewHandle& handle : entry.views)
    {
        if (!handle.is_valid())
            continue;

        m_textures.release_view(handle);

        handle = {};
    }
}

template <typename T>
bool GpuMaterialStorage<T>::prepare_material(FrameResources& frame, Handle handle, MaterialEntry& entry,
                                             const ogfx::Sampler* sampler)
{
    using Traits = GpuMaterialTraits<T>;

    // Acquire texture residency references
    if (!entry.textures_acquired)
    {
        if (!acquire_textures(entry.textures))
            return false;

        entry.textures_acquired = true;
    }

    // Acquire shared texture view references
    if (!acquire_views(entry))
        return false;

    ogfx::ResourceSetWriteInfo writes{};

    for (uint32_t binding = 0; binding < entry.views.size(); ++binding)
    {
        const ogfx::ImageView* view = m_textures.get_view(entry.views[binding]);

        if (!view)
            return false;

        ogfx::ImageBinding image{};
        image.binding = binding;
        image.image_state = ogfx::ImageState::ShaderRead;
        image.image_view = view;

        writes.textures.push_back(image);
    }

    if constexpr (Traits::sampler_binding.has_value())
    {
        if (!sampler)
            return false;

        auto& binding = writes.samplers.emplace_back();

        binding.binding = *Traits::sampler_binding;
        binding.sampler = sampler;
    }

    if (!entry.resource_set_acquired)
    {
        if (!frame.resource_sets->acquire(handle))
            return false;

        entry.resource_set_acquired = true;
    }

    if (!writes.textures.empty() || !writes.samplers.empty())
    {
        if constexpr (std::is_void_v<decltype(frame.resource_sets->update(handle, writes))>)
        {
            frame.resource_sets->update(handle, writes);
        }
        else
        {
            if (!frame.resource_sets->update(handle, writes))
                return false;
        }
    }

    entry.ready = true;

    return true;
}

template <typename T>
void GpuMaterialStorage<T>::process_pending_materials(FrameResources& frame, const ogfx::Sampler* sampler)
{
    for (auto it = frame.pending.begin(); it != frame.pending.end();)
    {
        const Handle handle = *it;
        auto material_it = frame.materials.find(handle);
        if (material_it == frame.materials.end())
        {
            it = frame.pending.erase(it);
            continue;
        }

        if (prepare_material(frame, handle, material_it->second, sampler))
            it = frame.pending.erase(it);
        else
            ++it;
    }
}

template <typename T>
void GpuMaterialStorage<T>::synchronize(uint32_t frame_index, const ogfx::Sampler* sampler)
{
    assert(frame_index < m_frames.size());

    FrameResources& frame = m_frames[frame_index];

    const uint64_t revision = m_usage.active_revision();

    if (frame.usage_revision != revision)
    {
        synchronize_active_materials(frame);

        frame.usage_revision = revision;
    }

    process_pending_materials(frame, sampler);
}

template <typename T>
bool GpuMaterialStorage<T>::is_ready(uint32_t frame_index, Handle handle) const
{
    if (frame_index >= m_frames.size())
        return false;

    const FrameResources& frame = m_frames[frame_index];

    const auto it = frame.materials.find(handle);
    return it != frame.materials.end() && it->second.ready;
}

template <typename T>
const ogfx::ResourceSet* GpuMaterialStorage<T>::resource_set(uint32_t frame_index, Handle handle) const
{
    if (!is_ready(frame_index, handle))
        return nullptr;

    return m_frames[frame_index].resource_sets->get(handle);
}

template <typename T>
void GpuMaterialStorage<T>::clear()
{
    for (FrameResources& frame : m_frames)
    {
        for (auto& [handle, entry] : frame.materials)
            release_entry(frame, handle, entry);

        frame.materials.clear();
        frame.pending.clear();

        frame.resource_sets.reset();
    }

    m_frames.clear();
}

} // namespace omega

#endif // OMEGA_GPU_MATERIAL_STORAGE_TPP