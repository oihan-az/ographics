#ifndef OMEGA_IMPORTING_ASSIMP_PBR_OPAQUE_MATERIAL_READER_HPP
#define OMEGA_IMPORTING_ASSIMP_PBR_OPAQUE_MATERIAL_READER_HPP

#include <omega_pbr_surface_editor/model/materials/imported_pbr_opaque_material.hpp>

struct aiMaterial;

namespace omega::importing
{

class AssimpTextureReader;

ImportedPbrOpaqueMaterial read_assimp_pbr_opaque_material(const aiMaterial& source, AssimpTextureReader& textures);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_ASSIMP_PBR_OPAQUE_MATERIAL_READER_HPP
