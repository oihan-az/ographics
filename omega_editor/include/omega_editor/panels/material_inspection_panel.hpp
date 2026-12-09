#ifndef OMEGA_EDITOR_MATERIAL_INSPECTION_PANEL_HPP
#define OMEGA_EDITOR_MATERIAL_INSPECTION_PANEL_HPP

#include <omega_editor/layout/panel_content.hpp>

namespace omega
{

class MaterialSystem;

} // namespace omega

namespace omega_editor
{

class MaterialAssetsPanel;
class MaterialEditorRegistry;

class MaterialInspectionPanel : public PanelContent
{
  public:
    MaterialInspectionPanel(omega::MaterialSystem& materials, const MaterialEditorRegistry& editors,
                            MaterialAssetsPanel& assets);

    const char* title() const override;

    void render() override;

  private:
    omega::MaterialSystem& m_materials;

    const MaterialEditorRegistry& m_editors;
    MaterialAssetsPanel& m_assets;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_INSPECTION_PANEL_HPP