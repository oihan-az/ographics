#ifndef OMEGA_MATERIAL_DATA_FEATURE_TPP
#define OMEGA_MATERIAL_DATA_FEATURE_TPP

#include <omega/graphics/graphics_system.hpp>

#include <stdexcept>
#include <utility>

namespace omega
{

template <typename T> 
void MaterialDataFeature::register_material()
{
    const std::type_index type = typeid(T);
    if (m_storages.contains(type))
        return;

    if (m_node)
        throw std::logic_error("Cannot register materials after feature build");

    RegisteredMaterial material{};

    material.layout_index = static_cast<uint32_t>(m_storages.size());

    auto storage = std::make_unique<GpuMaterialStorage<T>>(m_desc.graphics.materials(), m_desc.graphics.materials_usage(),
                                                           m_desc.graphics.gpu_textures(), m_desc.graphics.missing_texture());

    const auto* storage_ptr = storage.get();

    material.layout_desc = &storage_ptr->layout_desc();

    material.resource_set = [storage_ptr](uint32_t frame_index, uint32_t index, uint32_t generation)
    { return storage_ptr->resource_set(frame_index, MaterialHandle<T>{index, generation}); };

    material.is_ready = [storage_ptr](uint32_t frame_index, uint32_t index, uint32_t generation)
    { return storage_ptr->is_ready(frame_index, MaterialHandle<T>{index, generation}); };

    material.storage = std::move(storage);

    m_storages.emplace(type, std::move(material));
}

template <typename T> 
MaterialHandle<T> MaterialDataFeature::create_default_material(T material)
{
    const auto it = m_storages.find(typeid(T));

    if (it == m_storages.end())
        throw std::logic_error("Material type not registered");

    RegisteredMaterial& registered = it->second;

    if (registered.default_material.has_value())
        throw std::logic_error("Default material already created");

    auto& materials = m_desc.graphics.materials();

    const MaterialHandle<T> handle = materials.create(std::move(material));

    if (!handle.is_valid())
        throw std::runtime_error("Failed to create default material");

    m_desc.graphics.materials_usage().retain_root(handle);

    registered.default_material = handle;

    m_default_material_cleanup.emplace_back(
        [this, handle]()
        {
            m_desc.graphics.materials_usage().release_root(handle);
            m_desc.graphics.materials().destroy(handle);
        });

    return handle;
}

} // namespace omega

#endif // OMEGA_MATERIAL_DATA_FEATURE_TPP