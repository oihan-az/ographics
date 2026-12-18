#ifndef OMEGA_IMPORTING_MODEL_MATERIAL_IMPORT_REGISTRY_HPP
#define OMEGA_IMPORTING_MODEL_MATERIAL_IMPORT_REGISTRY_HPP

#include <omega_importing/model/model_import_context.hpp>

#include <any>
#include <functional>
#include <typeindex>
#include <stdexcept>
#include <unordered_map>

namespace omega::importing
{

class ModelMaterialImportRegistry
{
  public:
    template <typename TSource, typename THandle>
    void register_importer(std::function<THandle(const TSource&, ModelImportContext&)> importer)
    {
        if (!importer)
            throw std::invalid_argument("Invalid model material importer");

        add(typeid(TSource), [importer = std::move(importer)](const std::any& source, ModelImportContext& context)
            { return ErasedHandle::from(importer(std::any_cast<const TSource&>(source), context)); });
    }

    bool contains(std::type_index type) const;
    ErasedHandle import(const std::any& source, ModelImportContext& context) const;

  private:
    using Importer = std::function<ErasedHandle(const std::any&, ModelImportContext&)>;
    void add(std::type_index type, Importer importer);

    std::unordered_map<std::type_index, Importer> m_importers;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_MODEL_MATERIAL_IMPORT_REGISTRY_HPP
