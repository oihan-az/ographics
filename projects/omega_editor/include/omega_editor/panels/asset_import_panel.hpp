#ifndef OMEGA_EDITOR_ASSET_IMPORT_PANEL_HPP
#define OMEGA_EDITOR_ASSET_IMPORT_PANEL_HPP

#include <omega_importing/asset_file_importer.hpp>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/widgets/asset_import.hpp>

namespace omega_editor
{

// The editor can route file drops without knowing the concrete asset panel
class AssetImportTarget : public PanelContent
{
  public:
    virtual void import_file(const std::filesystem::path& path) = 0;
};

template <typename THandle> class AssetImportPanel : public AssetImportTarget
{
  public:
    explicit AssetImportPanel(omega::importing::AssetFileImporter& importer) : m_importer(importer) {}

    void import_file(const std::filesystem::path& path) final
    {
        const auto imported = m_importer.import(typeid(THandle), path);
        if (!imported.empty())
        {
            const auto& id = imported.back();
            select(THandle{id.index, id.generation});
        }
    }

    virtual bool select(THandle handle) = 0;

  protected:
    void render_import_hint() const
    {
        const auto extensions = m_importer.supported_extensions(typeid(THandle));
        widgets::render_asset_import_hint(extensions);
    }

  private:
    omega::importing::AssetFileImporter& m_importer;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_ASSET_IMPORT_PANEL_HPP
