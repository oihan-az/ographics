#ifndef OMEGA_EDITOR_MODEL_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_MODEL_ASSETS_PANEL_HPP

#include <omega/model/model_handle.hpp>

#include <utility>
#include <omega_editor/panels/asset_import_panel.hpp>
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

class ModelAssetsPanel : public AssetImportPanel<omega::ModelHandle>
{
  public:
    ModelAssetsPanel(const omega::ModelSystem& models, EditorSelection& selection, omega::AssetFileImporter& importer);

    const char* title() const override;

    void render() override;
    void set_authoring(AssetAuthoringRegistry& authoring)
    {
        m_browser.set_authoring(authoring, [](std::type_index type) { return type == typeid(omega::ModelHandle); });
    }

    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    bool select(omega::ModelHandle handle) override;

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
