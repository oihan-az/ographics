#ifndef OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP

#include <omega/texture/texture_handle.hpp>

#include <utility>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_filter.hpp>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class TextureThumbnailCache;

class TextureAssetsPanel : public PanelContent
{
  public:
    TextureAssetsPanel(const omega::GraphicsAssetSystem& assets, EditorSelection& selection);

    const char* title() const override;

    void render() override;
    void set_asset_actions(widgets::AssetBrowser::CanEdit can_edit, widgets::AssetBrowser::Rename rename,
                           widgets::AssetBrowser::Duplicate duplicate = {})
    {
        m_browser.set_actions(std::move(can_edit), std::move(rename), std::move(duplicate));
    }

    void set_thumbnail_cache(TextureThumbnailCache& thumbnails);

    bool select(omega::TextureHandle handle);

    std::optional<ImTextureID> get_thumbnail(omega::TextureHandle handle, uint32_t array_layer = 0);

  private:
    const omega::GraphicsAssetSystem& m_assets;

    EditorSelection& m_selection;

    widgets::AssetBrowser m_browser;

    std::vector<widgets::AssetBrowserItem> collect_assets() const;

    TextureThumbnailCache* m_thumbnails = nullptr;

    widgets::AssetFilter m_filter = widgets::AssetFilter::All;

    omega::TextureHandle m_last_selected;
    int m_preview_layer = 0;

    void render_overview();
    void render_toolbar(omega::TextureHandle selected);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_ASSETS_PANEL_HPP
