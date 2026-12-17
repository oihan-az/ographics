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
    void set_asset_actions(widgets::AssetBrowser::CanEdit can_edit, widgets::AssetBrowser::Rename rename,
                           widgets::AssetBrowser::Duplicate duplicate = {})
    {
        m_browser.set_actions(std::move(can_edit), std::move(rename), std::move(duplicate));
    }

    bool select(const widgets::AssetBrowserKey& key);
    void add_create_action(std::string name, std::function<widgets::AssetBrowserKey()> create)
    {
        m_create.emplace_back(std::move(name), std::move(create));
    }

    void set_thumbnail_cache(RenderedThumbnailCache& cache);
    std::optional<ImTextureID> get_thumbnail(const widgets::AssetBrowserKey& key, bool priority = false);

    void set_texture_thumbnail_cache(TextureThumbnailCache& cache);

  private:
    const omega::GraphicsAssetSystem& m_materials;

    EditorSelection& m_selection;

    const MaterialEditorRegistry& m_editors;

    widgets::AssetBrowser m_browser;
    std::vector<std::pair<std::string, std::function<widgets::AssetBrowserKey()>>> m_create;
    std::string m_create_error;

    RenderedThumbnailCache* m_thumbnail_cache = nullptr;
    TextureThumbnailCache* m_texture_thumbnail_cache = nullptr;

    widgets::AssetFilter m_filter = widgets::AssetFilter::All;

    void render_overview(size_t loaded, size_t active);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_HPP
