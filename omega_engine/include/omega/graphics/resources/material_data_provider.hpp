#ifndef OMEGA_MATERIAL_DATA_PROVIDER_HPP
#define OMEGA_MATERIAL_DATA_PROVIDER_HPP

#include <omega/material/material_handle.hpp>

#include <any>
#include <cstdint>
#include <stdexcept>
#include <typeindex>

namespace ogfx
{

class ResourceSet;
struct ResourceSetLayoutDesc;

} // namespace ogfx

namespace omega
{

class IMaterialDataProvider
{
  public:
    virtual ~IMaterialDataProvider() = default;

    template <typename T> const ogfx::ResourceSetLayoutDesc& resource_set_layout_desc() const
    {
        const auto* layout = find_resource_set_layout(typeid(T));

        if (!layout)
            throw std::logic_error("Material type not registered");

        return *layout;
    }

    template <typename T> const ogfx::ResourceSet* resource_set(uint32_t frame_index, MaterialHandle<T> handle) const
    {
        return find_resource_set(typeid(T), frame_index, handle.index, handle.generation);
    }

    template <typename T> bool is_ready(uint32_t frame_index, MaterialHandle<T> handle) const
    {
        return is_material_ready(typeid(T), frame_index, handle.index, handle.generation);
    }

    template <typename T> MaterialHandle<T> default_material() const
    {
        const auto* value = find_default_material(typeid(T));
        if (!value)
            return {};

        const auto* handle = std::any_cast<MaterialHandle<T>>(value);
        return handle ? *handle : MaterialHandle<T>{};
    }

  protected:
    virtual const ogfx::ResourceSetLayoutDesc* find_resource_set_layout(std::type_index type) const = 0;

    virtual const ogfx::ResourceSet* find_resource_set(std::type_index type, uint32_t frame_index, uint32_t index,
                                                       uint32_t generation) const = 0;

    virtual bool is_material_ready(std::type_index type, uint32_t frame_index, uint32_t index,
                                   uint32_t generation) const = 0;

    virtual const std::any* find_default_material(std::type_index type) const = 0;
};

} // namespace omega

#endif // OMEGA_MATERIAL_DATA_PROVIDER_HPP