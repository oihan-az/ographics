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

    material.storage = std::make_unique<GpuMaterialStorage<T>>(
        m_desc.graphics.materials(), m_desc.graphics.materials_usage(), 
        m_desc.graphics.gpu_textures(), m_desc.graphics.missing_texture());

    m_storages.emplace(type, std::move(material));
}

template <typename T> 
const GpuMaterialStorage<T>* MaterialDataFeature::find_storage() const
{
    const auto it = m_storages.find(typeid(T));

    if (it == m_storages.end())
        return nullptr;

    return static_cast<const GpuMaterialStorage<T>*>(it->second.storage.get());
}

template <typename T> 
const ogfx::ResourceSetLayoutDesc& MaterialDataFeature::resource_set_layout_desc() const
{
    const auto* storage = find_storage<T>();

    if (!storage)
        throw std::logic_error("Material type not registered");

    return storage->layout_desc();
}

template <typename T>
const ogfx::ResourceSet* MaterialDataFeature::resource_set(uint32_t frame_index, MaterialHandle<T> handle) const
{
    const auto* storage = find_storage<T>();

    return storage ? storage->resource_set(frame_index, handle) : nullptr;
}

template <typename T> 
bool MaterialDataFeature::is_ready(uint32_t frame_index, MaterialHandle<T> handle) const
{
    const auto* storage = find_storage<T>();

    return storage && storage->is_ready(frame_index, handle);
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

template <typename T> 
MaterialHandle<T> MaterialDataFeature::default_material() const
{
    const auto it = m_storages.find(typeid(T));

    if (it == m_storages.end())
        return {};

    const auto* handle = std::any_cast<MaterialHandle<T>>(&it->second.default_material);

    return handle ? *handle : MaterialHandle<T>{};
}

} // namespace omega

#endif // OMEGA_MATERIAL_DATA_FEATURE_TPP