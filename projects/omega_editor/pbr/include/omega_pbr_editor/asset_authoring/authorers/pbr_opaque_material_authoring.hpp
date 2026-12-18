#ifndef OMEGA_EDITOR_PBR_OPAQUE_MATERIAL_AUTHORING_HPP
#define OMEGA_EDITOR_PBR_OPAQUE_MATERIAL_AUTHORING_HPP

namespace omega
{
class GraphicsAssetSystem;
} // namespace omega

namespace omega_editor
{
class AssetAuthoringRegistry;

void register_pbr_opaque_material_authoring(AssetAuthoringRegistry& registry, omega::GraphicsAssetSystem& assets);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PBR_OPAQUE_MATERIAL_AUTHORING_HPP
