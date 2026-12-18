#ifndef OMEGA_IMPORTING_MODEL_PRIMITIVE_REGISTRY_HPP
#define OMEGA_IMPORTING_MODEL_PRIMITIVE_REGISTRY_HPP

#include <omega_importing/prefab_import_builder.hpp>
#include <omega_graphics/mesh/mesh_handle.hpp>

#include <functional>
#include <stdexcept>
#include <typeindex>
#include <unordered_map>

namespace omega::importing
{

class ModelPrimitiveRegistry
{
  public:
    template <typename THandle>
    void register_handler(std::function<void(PrefabImportBuilder&, size_t, MeshHandle, THandle)> write)
    {
        if (!write)
            throw std::invalid_argument("Invalid primitive handler");

        add(typeid(THandle),
            [write = std::move(write)](PrefabImportBuilder& builder, size_t entity, MeshHandle mesh,
                                       ErasedHandle material)
            {
                const THandle handle{material.index, material.generation};
                if (!handle.is_valid())
                    throw std::invalid_argument("Invalid primitive material");
                write(builder, entity, mesh, handle);
            });
    }

    bool contains(std::type_index type) const;
    void write(PrefabImportBuilder& builder, size_t entity, MeshHandle mesh, ErasedHandle material) const;

  private:
    using Handler = std::function<void(PrefabImportBuilder&, size_t, MeshHandle, ErasedHandle)>;
    void add(std::type_index type, Handler handler);

    std::unordered_map<std::type_index, Handler> m_handlers;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_MODEL_PRIMITIVE_REGISTRY_HPP
