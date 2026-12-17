#ifndef OMEGA_EDITOR_MESH_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_MESH_ASSETS_PANEL_HPP

#include <omega/mesh/mesh_handle.hpp>

#include <utility>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_filter.hpp>

#include <imgui.h>

#include <optional>
#include <vector>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;

class MeshAssetsPanel : public PanelContent
{
  public:
    MeshAssetsPanel(const omega::GraphicsAssetSystem& assets, EditorSelection& selection);

    const char* title() const override;

    void render() override;
    void set_asset_actions(widgets::AssetBrowser::CanEdit can_edit, widgets::AssetBrowser::Rename rename,
                           widgets::AssetBrowser::Duplicate duplicate = {})
    {
        m_browser.set_actions(std::move(can_edit), std::move(rename), std::move(duplicate));
    }

    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    bool select(omega::MeshHandle handle);

    std::optional<ImTextureID> get_thumbnail(omega::MeshHandle handle, bool priority = false);

  private:
    void render_overview();
    void render_toolbar();

    std::vector<widgets::AssetBrowserItem> collect_assets() const;

    const omega::GraphicsAssetSystem& m_assets;

    EditorSelection& m_selection;

    RenderedThumbnailCache* m_thumbnails = nullptr;

    widgets::AssetBrowser m_browser;

    widgets::AssetFilter m_filter = widgets::AssetFilter::All;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MESH_ASSETS_PANEL_HPP
