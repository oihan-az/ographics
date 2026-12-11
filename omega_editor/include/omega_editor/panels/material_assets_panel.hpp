#ifndef OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_HPP

#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/selection/selection.hpp>

namespace omega
{

class MaterialSystem;
class MaterialUsageSystem;

} // namespace omega

namespace omega_editor
{

class MaterialEditorRegistry;
class MaterialThumbnailCache;
class TextureThumbnailCache;

class MaterialAssetsPanel : public PanelContent
{
  public:
    MaterialAssetsPanel(const omega::MaterialSystem& materials, const omega::MaterialUsageSystem& usage,
                        const MaterialEditorRegistry& editors, EditorSelection& selection);

    const char* title() const override;

    void render() override;

    bool select(const widgets::AssetBrowserKey& key);

    void set_thumbnail_cache(MaterialThumbnailCache& cache);
    std::optional<ImTextureID> get_thumbnail(const widgets::AssetBrowserKey& key, bool priority = false);

    void set_texture_thumbnail_cache(TextureThumbnailCache& cache);

  private:
    const omega::MaterialSystem& m_materials;
    const omega::MaterialUsageSystem& m_usage;

    EditorSelection& m_selection;

    const MaterialEditorRegistry& m_editors;

    widgets::AssetBrowser m_browser;

    MaterialThumbnailCache* m_thumbnail_cache = nullptr;
    TextureThumbnailCache* m_texture_thumbnail_cache = nullptr;

    bool m_active_only = false;

    void render_overview(size_t loaded, size_t active);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_ASSETS_PANEL_HPP