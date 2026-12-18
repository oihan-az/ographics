#ifndef OMEGA_EDITOR_OPAQUE_MATERIAL_EDITOR_HPP
#define OMEGA_EDITOR_OPAQUE_MATERIAL_EDITOR_HPP

namespace omega
{

struct OpaqueMaterial;

} // namespace omega

namespace omega_editor
{

struct MaterialEditorContext;
bool edit_opaque_material(omega::OpaqueMaterial& material, MaterialEditorContext& ctx);

} // namespace omega_editor

#endif // OMEGA_EDITOR_OPAQUE_MATERIAL_EDITOR_HPP
