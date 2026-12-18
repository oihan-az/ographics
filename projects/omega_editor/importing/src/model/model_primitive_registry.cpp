#include <omega_importing/model/model_primitive_registry.hpp>

namespace omega::importing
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

void ModelPrimitiveRegistry::write(PrefabImportBuilder& builder, size_t entity, MeshHandle mesh,
                                   ErasedHandle material) const
{
    const auto it = m_handlers.find(material.type);
    if (it == m_handlers.end() || !mesh.is_valid())
        throw std::invalid_argument("No handler for imported primitive");

    it->second(builder, entity, mesh, material);
}

} // namespace omega::importing
