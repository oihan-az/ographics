#ifndef OMEGA_EDITOR_TEXTURE_SELECTION_HANDLER_HPP
#define OMEGA_EDITOR_TEXTURE_SELECTION_HANDLER_HPP

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class AssetSelectionRegistry;
struct AssetSelectionNavigation;
class TextureInspector;
class TextureAssetsPanel;

void register_texture_selection_handler(AssetSelectionRegistry& registry, const omega::GraphicsAssetSystem& assets,
                                        TextureInspector& inspector, TextureAssetsPanel& panel,
                                        AssetSelectionNavigation navigation);

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_SELECTION_HANDLER_HPP
