#ifndef OMEGA_EDITOR_PREFAB_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_PREFAB_ASSETS_PANEL_HPP

#include <omega_scene/prefab/prefab_handle.hpp>

#include <utility>
#include <omega_editor/panels/asset_import_panel.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/widgets/asset_browser.hpp>

#include <optional>
#include <vector>

namespace omega
{

class PrefabSystem;

} // namespace omega

namespace omega_editor
{

class HierarchyPanel;
class RenderedThumbnailCache;

class PrefabAssetsPanel : public AssetImportPanel<omega::PrefabHandle>
{
  public:
    PrefabAssetsPanel(const omega::PrefabSystem& prefabs, EditorSelection& selection,
                      omega::importing::AssetFileImporter& importer, HierarchyPanel& hierarchy);

    const char* title() const override;

    void render() override;
    void set_authoring(AssetAuthoringRegistry& authoring)
    {
        m_browser.set_authoring(authoring, [](std::type_index type) { return type == typeid(omega::PrefabHandle); });
    }

    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    bool select(omega::PrefabHandle handle) override;

    std::optional<ImTextureID> get_thumbnail(omega::PrefabHandle handle, bool priority = false);

  private:
    void render_overview();

    std::vector<widgets::AssetBrowserItem> collect_assets() const;

    const omega::PrefabSystem& m_prefabs;

    EditorSelection& m_selection;
    HierarchyPanel& m_hierarchy;

    RenderedThumbnailCache* m_thumbnails = nullptr;

    widgets::AssetBrowser m_browser;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREFAB_ASSETS_PANEL_HPP
