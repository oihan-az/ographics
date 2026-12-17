#ifndef OMEGA_EDITOR_MODEL_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_MODEL_ASSETS_PANEL_HPP

#include <omega/model/model_handle.hpp>

#include <utility>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/widgets/asset_browser.hpp>

#include <optional>
#include <vector>

namespace omega
{

class ModelSystem;

} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;

class ModelAssetsPanel : public PanelContent
{
  public:
    ModelAssetsPanel(const omega::ModelSystem& models, EditorSelection& selection);

    const char* title() const override;

    void render() override;
    void set_asset_actions(widgets::AssetBrowser::CanEdit can_edit, widgets::AssetBrowser::Rename rename,
                           widgets::AssetBrowser::Duplicate duplicate = {})
    {
        m_browser.set_actions(std::move(can_edit), std::move(rename), std::move(duplicate));
    }

    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    bool select(omega::ModelHandle handle);

    std::optional<ImTextureID> get_thumbnail(omega::ModelHandle handle, bool priority = false);

  private:
    void render_overview();

    std::vector<widgets::AssetBrowserItem> collect_assets() const;

    const omega::ModelSystem& m_models;

    EditorSelection& m_selection;

    RenderedThumbnailCache* m_thumbnails = nullptr;

    widgets::AssetBrowser m_browser;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODEL_ASSETS_PANEL_HPP
