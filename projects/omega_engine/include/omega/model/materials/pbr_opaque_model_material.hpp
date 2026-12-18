#ifndef OMEGA_PBR_OPAQUE_MODEL_MATERIAL_HPP
#define OMEGA_PBR_OPAQUE_MODEL_MATERIAL_HPP

namespace omega
{

class ModelMaterialImportRegistry;
class ModelPrimitiveRegistry;

void register_pbr_opaque_model_material(ModelMaterialImportRegistry& importers, ModelPrimitiveRegistry& primitives);

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_MODEL_MATERIAL_HPP
