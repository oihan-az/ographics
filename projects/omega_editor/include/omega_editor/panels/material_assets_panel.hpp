#ifndef OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_HPP

#include <utility>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/widgets/asset_filter.hpp>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class MaterialEditorRegistry;
class RenderedThumbnailCache;
class TextureThumbnailCache;

class MaterialAssetsPanel : public PanelContent
{
  public:
    MaterialAssetsPanel(const omega::GraphicsAssetSystem& materials, const MaterialEditorRegistry& editors,
                        EditorSelection& selection);

    const char* title() const override;

    void render() override;
    void set_authoring(AssetAuthoringRegistry& authoring);

    bool select(const widgets::AssetBrowserKey& key);

    void set_thumbnail_cache(RenderedThumbnailCache& cache);
    std::optional<ImTextureID> get_thumbnail(const widgets::AssetBrowserKey& key, bool priority = false);

    void set_texture_thumbnail_cache(TextureThumbnailCache& cache);

  private:
    const omega::GraphicsAssetSystem& m_materials;

    EditorSelection& m_selection;

    const MaterialEditorRegistry& m_editors;

    widgets::AssetBrowser m_browser;

    RenderedThumbnailCache* m_thumbnail_cache = nullptr;
    TextureThumbnailCache* m_texture_thumbnail_cache = nullptr;

    widgets::AssetFilter m_filter = widgets::AssetFilter::All;

    void render_overview(size_t loaded, size_t active);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_HPP
