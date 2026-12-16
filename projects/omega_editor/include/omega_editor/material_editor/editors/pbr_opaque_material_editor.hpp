#ifndef OMEGA_EDITOR_PBR_OPAQUE_MATERIAL_EDITOR_HPP
#define OMEGA_EDITOR_PBR_OPAQUE_MATERIAL_EDITOR_HPP

namespace omega
{

struct PbrOpaqueMaterial;

} // namespace omega

namespace omega_editor
{

struct MaterialEditorContext;
bool edit_pbr_opaque_material(omega::PbrOpaqueMaterial& material, MaterialEditorContext& ctx);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PBR_OPAQUE_MATERIAL_EDITOR_HPP
