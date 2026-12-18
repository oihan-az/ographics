#ifndef OMEGA_IMPORTING_PBR_OPAQUE_MODEL_MATERIAL_HPP
#define OMEGA_IMPORTING_PBR_OPAQUE_MODEL_MATERIAL_HPP

namespace omega::importing
{

class ModelMaterialImportRegistry;
class ModelPrimitiveRegistry;

void register_pbr_opaque_model_material(ModelMaterialImportRegistry& importers);
void register_pbr_opaque_model_primitive(ModelPrimitiveRegistry& primitives);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_PBR_OPAQUE_MODEL_MATERIAL_HPP
