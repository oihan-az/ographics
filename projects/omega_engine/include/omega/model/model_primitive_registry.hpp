#ifndef OMEGA_MODEL_PRIMITIVE_REGISTRY_HPP
#define OMEGA_MODEL_PRIMITIVE_REGISTRY_HPP

#include <omega/core/entity/entity.hpp>
#include <omega/model/loaded_model.hpp>

#include <functional>
#include <stdexcept>
#include <typeindex>
#include <unordered_map>
#include <utility>

namespace omega
{

class ComponentSystem;

class ModelPrimitiveRegistry
{
  public:
    template <typename THandle>
    void register_handler(std::function<bool(Entity, MeshHandle, THandle, ComponentSystem&)> instantiate)
    {
        if (!instantiate)
            throw std::invalid_argument("Invalid model primitive handler");

        add(typeid(THandle),
            [instantiate = std::move(instantiate)](Entity entity, const LoadedPrimitive& primitive,
                                                   ComponentSystem& components)
            {
                const THandle material{primitive.material.index, primitive.material.generation};
                return material.is_valid() && instantiate(entity, primitive.mesh, material, components);
            });
    }

    bool contains(std::type_index type) const;
    bool instantiate(Entity entity, const LoadedPrimitive& primitive, ComponentSystem& components) const;

  private:
    using Handler = std::function<bool(Entity, const LoadedPrimitive&, ComponentSystem&)>;
    void add(std::type_index type, Handler handler);

    std::unordered_map<std::type_index, Handler> m_handlers;
};

} // namespace omega

#endif // OMEGA_MODEL_PRIMITIVE_REGISTRY_HPP
