#ifndef OMEGA_IMPORTING_OPAQUE_MODEL_MATERIAL_HPP
#define OMEGA_IMPORTING_OPAQUE_MODEL_MATERIAL_HPP

#include <omega_opaque_material_editor/model/materials/imported_opaque_material.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>
#include <omega_graphics/material/material_handle.hpp>

namespace omega::importing
{

class ModelImportContext;

MaterialHandle<OpaqueMaterial> import_opaque_material(const ImportedOpaqueMaterial& source,
                                                      ModelImportContext& context);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_OPAQUE_MODEL_MATERIAL_HPP
