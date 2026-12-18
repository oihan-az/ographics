#include <omega_importing/model/model_material_import_registry.hpp>

#include <stdexcept>

namespace omega::importing
{

void ModelMaterialImportRegistry::add(std::type_index type, Importer importer)
{
    if (!m_importers.emplace(type, std::move(importer)).second)
        throw std::invalid_argument("Model material importer already registered");
}

bool ModelMaterialImportRegistry::contains(std::type_index type) const
{
    return m_importers.contains(type);
}

ErasedHandle ModelMaterialImportRegistry::import(const std::any& source, ModelImportContext& context) const
{
    const auto it = m_importers.find(source.type());
    if (it == m_importers.end())
        throw std::invalid_argument("Unsupported imported material type");

    const auto material = it->second(source, context);
    if (!context.owns(material))
        throw std::runtime_error("Material importer returned an asset not owned by the import transaction");

    return material;
}

} // namespace omega::importing
