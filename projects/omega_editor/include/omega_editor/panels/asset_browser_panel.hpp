#ifndef OMEGA_EDITOR_ASSET_BROWSER_PANEL_HPP
#define OMEGA_EDITOR_ASSET_BROWSER_PANEL_HPP

#include <omega_editor/layout/panel_content.hpp>
#include <omega_importing/asset_file_importer.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_filter.hpp>
#include <omega_graphics/mesh/mesh_handle.hpp>
#include <omega_graphics/texture/texture_handle.hpp>
#include <omega_scene/prefab/prefab_handle.hpp>

#include <map>
#include <set>

namespace omega
{
class Engine;
class Project;
} // namespace omega

namespace omega_editor
{
class HierarchyPanel;
class MaterialEditorRegistry;
class RenderedThumbnailCache;
class TextureThumbnailCache;

class AssetBrowserPanel : public PanelContent
{
  public:
    AssetBrowserPanel(omega::Engine& engine, const MaterialEditorRegistry& materials, EditorSelection& selection,
                      omega::importing::AssetFileImporter& importer, HierarchyPanel& hierarchy,
                      AssetAuthoringRegistry& authoring);

    const char* title() const override;
    void render() override;
    bool generate_thumbnails() const { return m_generate_thumbnails; }
    void set_generate_thumbnails(bool enabled) { m_generate_thumbnails = enabled; }
    void import_file(const std::filesystem::path& path);
    void set_thumbnail_caches(RenderedThumbnailCache& rendered, TextureThumbnailCache& textures);
    void note_saved_scene(std::filesystem::path relative);
    void open_project(const omega::Project& project);
    void set_scene_open_enabled(bool enabled) { m_scene_open_enabled = enabled; }
    std::optional<std::filesystem::path> take_scene_request();

    bool select(widgets::AssetBrowserKey key);
    template <typename T> bool select(T handle) { return select(widgets::asset_browser_key(handle)); }

    std::optional<ImTextureID> mesh_thumbnail(omega::MeshHandle handle, bool priority = false);
    std::optional<ImTextureID> texture_thumbnail(omega::TextureHandle handle, uint32_t layer = 0);
    std::optional<ImTextureID> material_thumbnail(const widgets::AssetBrowserKey& key, bool priority = false);

  private:
    enum class Type
    {
        All,
        Scenes,
        Materials,
        Meshes,
        Textures,
        Prefabs
    };

    using Path = std::filesystem::path;
    using Key = widgets::AssetBrowserKey;
    using Items = std::vector<widgets::AssetBrowserItem>;
    using Folders = std::set<Path>;
    using Locations = std::map<std::string, Path>;

    Type asset_type(Key key) const;
    bool contains(Key key) const;
    static const char* type_name(Type type);
    std::optional<std::string> storage_key(Key key) const;
    Path location(Key key) const;
    const Path* scene_path(Key key) const;

    void collect_meshes(Items& items) const;
    void collect_textures(Items& items) const;
    void collect_materials(Items& items) const;
    void collect_prefabs(Items& items) const;
    void collect_scenes(Items& items) const;
    void collect_items();
    void describe_item(widgets::AssetBrowserItem& item, bool tooltip) const;
    void describe_mesh(widgets::AssetBrowserItem& item, bool columns) const;
    void describe_texture(widgets::AssetBrowserItem& item, bool columns) const;
    void describe_material(widgets::AssetBrowserItem& item, bool columns) const;
    void describe_prefab(widgets::AssetBrowserItem& item, bool columns) const;
    bool matches_filter(Key key, const omega::AssetInfo& info) const;
    bool in_folder(Key key) const;

    void render_mesh_overview();
    void render_texture_overview();
    void render_material_overview();
    void render_prefab_overview();
    void render_overview();
    void render_texture_layer();
    void render_entity_drop(const ImVec2& origin, const ImVec2& size);
    void begin_asset_drag(Key key);
    std::optional<ImTextureID> thumbnail(Key key);
    void open_scene(Key key);
    void select_authored(Key key, const Path& folder);

    void refresh_scenes();
    void render_folders();
    void render_folder_row(const Path& folder);
    void render_folder_dialog();
    void render_move_menu(Key key);
    void move_assets(std::span<const Key> keys, const Path& folder);
    void save_folders(Folders folders, Locations locations);
    void edit_folder(const std::string& name);
    void remove_folder(const Path& folder);
    void move_asset(Key key, const Path& folder);

    omega::Engine& m_engine;
    const MaterialEditorRegistry& m_material_editors;
    EditorSelection& m_selection;
    omega::importing::AssetFileImporter& m_importer;
    HierarchyPanel& m_hierarchy;
    RenderedThumbnailCache* m_rendered = nullptr;
    TextureThumbnailCache* m_textures = nullptr;
    widgets::AssetBrowser m_browser;
    widgets::AssetFilter m_filter = widgets::AssetFilter::All;
    Type m_type = Type::All;
    Items m_items;
    omega::TextureHandle m_last_texture;
    int m_preview_layer = 0;

    Path m_project_root;
    Path m_folder_file;
    Path m_folder;
    Folders m_folders;
    Locations m_locations;
    std::optional<Path> m_edit_folder;
    std::optional<Path> m_remove_folder;
    bool m_rename_folder = false;
    bool m_open_folder_dialog = false;
    std::string m_folder_name;
    std::string m_folder_error;
    std::string m_error;

    std::vector<Path> m_scene_paths;
    std::vector<Key> m_saved_scenes;
    std::map<Path, uint32_t> m_scene_ids;
    std::optional<Key> m_selected_scene;
    std::optional<Path> m_scene_request;
    bool m_generate_thumbnails = true;
    bool m_scene_open_enabled = true;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_ASSET_BROWSER_PANEL_HPP
