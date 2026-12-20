#ifndef OMEGA_EDITOR_PANEL_ASSET_SETTINGS_HPP
#define OMEGA_EDITOR_PANEL_ASSET_SETTINGS_HPP

#include <omega_editor/layout/panel_content.hpp>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class AssetSettingsPanel : public PanelContent
{
  public:
    AssetSettingsPanel(omega::GraphicsAssetSystem& assets);

    const char* title() const override;

    void render() override;

    bool generate_thumbnails() const { return m_generate_thumbnails; }
    void set_generate_thumbnails(bool enabled) { m_generate_thumbnails = enabled; }

  private:
    omega::GraphicsAssetSystem& m_assets;

    bool m_generate_thumbnails = true;

    void render_memory();

    void render_budgets();

    void render_streaming();

    void render_eviction();

    void render_previews();
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PANEL_ASSET_SETTINGS_HPP
