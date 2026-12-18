#include <omega/model/register_model_materials.hpp>
#include <omega/model/model_system.hpp>
#include <omega/model/materials/pbr_opaque_model_material.hpp>

namespace omega
{

void register_model_materials(ModelSystem& models)
{
    register_pbr_opaque_model_material(models.material_importers(), models.primitive_handlers());
}

} // namespace omega
