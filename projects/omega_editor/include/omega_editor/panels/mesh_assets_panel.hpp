#ifndef OMEGA_EDITOR_MESH_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_MESH_ASSETS_PANEL_HPP

#include <omega_graphics/mesh/mesh_handle.hpp>

#include <utility>
#include <omega_editor/panels/asset_import_panel.hpp>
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

class MeshAssetsPanel : public AssetImportPanel<omega::MeshHandle>
{
  public:
    MeshAssetsPanel(const omega::GraphicsAssetSystem& assets, EditorSelection& selection,
                    omega::importing::AssetFileImporter& importer);

    const char* title() const override;

    void render() override;
    void set_authoring(AssetAuthoringRegistry& authoring)
    {
        m_browser.set_authoring(authoring, [](std::type_index type) { return type == typeid(omega::MeshHandle); });
    }

    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    bool select(omega::MeshHandle handle) override;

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
