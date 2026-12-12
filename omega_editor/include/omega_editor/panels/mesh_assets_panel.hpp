#ifndef OMEGA_EDITOR_MESH_ASSETS_PANEL_HPP
#define OMEGA_EDITOR_MESH_ASSETS_PANEL_HPP

#include <omega/mesh/mesh_handle.hpp>

#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/widgets/asset_browser.hpp>

#include <imgui.h>

#include <optional>
#include <vector>

namespace omega
{

class MeshSystem;
class GpuMeshSystem;

} // namespace omega

namespace omega_editor
{

class MeshThumbnailCache;

class MeshAssetsPanel : public PanelContent
{
  public:
    MeshAssetsPanel(const omega::MeshSystem& meshes, const omega::GpuMeshSystem& gpu_meshes,
                    EditorSelection& selection);

    const char* title() const override;

    void render() override;

    void set_thumbnail_cache(MeshThumbnailCache& cache);

    bool select(omega::MeshHandle handle);

    std::optional<ImTextureID> get_thumbnail(omega::MeshHandle handle, bool priority = false);

  private:
    void render_overview();
    void render_toolbar();

    std::vector<widgets::AssetBrowserItem> collect_assets() const;

    const omega::MeshSystem& m_meshes;
    const omega::GpuMeshSystem& m_gpu_meshes;

    EditorSelection& m_selection;

    MeshThumbnailCache* m_thumbnails = nullptr;

    widgets::AssetBrowser m_browser;

    bool m_resident_only = false;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MESH_ASSETS_PANEL_HPP