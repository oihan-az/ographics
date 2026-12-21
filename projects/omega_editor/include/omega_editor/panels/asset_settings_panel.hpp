#ifndef OMEGA_EDITOR_PANEL_ASSET_SETTINGS_HPP
#define OMEGA_EDITOR_PANEL_ASSET_SETTINGS_HPP

namespace omega
{

struct AssetBudget;

} // namespace omega

namespace omega_editor
{

class AssetSettingsPanel
{
  public:
    void render(omega::AssetBudget& budget);

  private:
    void render_budgets(omega::AssetBudget& budget);

    void render_streaming(omega::AssetBudget& budget);

    void render_eviction(omega::AssetBudget& budget);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PANEL_ASSET_SETTINGS_HPP
