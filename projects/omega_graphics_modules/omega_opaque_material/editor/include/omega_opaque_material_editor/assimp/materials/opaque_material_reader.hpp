#ifndef OMEGA_IMPORTING_ASSIMP_OPAQUE_MATERIAL_READER_HPP
#define OMEGA_IMPORTING_ASSIMP_OPAQUE_MATERIAL_READER_HPP

#include <omega_opaque_material_editor/model/materials/imported_opaque_material.hpp>

struct aiMaterial;

namespace omega::importing
{

class AssimpTextureReader;

ImportedOpaqueMaterial read_assimp_opaque_material(const aiMaterial& source, AssimpTextureReader& textures);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_ASSIMP_OPAQUE_MATERIAL_READER_HPP
