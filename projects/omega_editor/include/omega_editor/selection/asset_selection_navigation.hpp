#ifndef OMEGA_EDITOR_ASSET_SELECTION_NAVIGATION_HPP
#define OMEGA_EDITOR_ASSET_SELECTION_NAVIGATION_HPP

#include <omega_editor/layout/tabbed_panel.hpp>

namespace omega_editor
{

struct AssetSelectionNavigation
{
    TabbedPanel& assets_panel;
    TabbedPanel& properties_panel;
    const PanelContent& inspector;

    template <typename TPanel, typename THandle> bool select(TPanel& panel, THandle handle) const
    {
        if (!panel.select(handle))
            return false;

        assets_panel.select_content(panel);
        properties_panel.select_content(inspector);
        return true;
    }
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_ASSET_SELECTION_NAVIGATION_HPP
