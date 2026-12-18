#include <omega/model/model_primitive_registry.hpp>

namespace omega
{

void ModelPrimitiveRegistry::add(std::type_index type, Handler handler)
{
    if (!m_handlers.emplace(type, std::move(handler)).second)
        throw std::invalid_argument("Model primitive handler already registered");
}

bool ModelPrimitiveRegistry::contains(std::type_index type) const
{
    return m_handlers.contains(type);
}

bool ModelPrimitiveRegistry::instantiate(Entity entity, const LoadedPrimitive& primitive,
                                         ComponentSystem& components) const
{
    const auto it = m_handlers.find(primitive.material.type);
    return it != m_handlers.end() && primitive.mesh.is_valid() && it->second(entity, primitive, components);
}

} // namespace omega
