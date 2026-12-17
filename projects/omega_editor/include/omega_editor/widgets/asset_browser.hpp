#ifndef OMEGA_EDITOR_ASSET_BROWSER_HPP
#define OMEGA_EDITOR_ASSET_BROWSER_HPP

#include <imgui.h>

#include <cstdint>
#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <typeindex>
#include <vector>
#include <array>

namespace omega_editor
{
class AssetAuthoringRegistry;
} // namespace omega_editor

namespace omega_editor::widgets
{

struct AssetBrowserKey
{
    std::type_index type = typeid(void);

    uint32_t index = 0;
    uint32_t generation = 0;

    bool operator==(const AssetBrowserKey&) const = default;
};

struct AssetBrowserKeyHash
{
    size_t operator()(const AssetBrowserKey& key) const
    {
        size_t hash = key.type.hash_code();
        hash ^= std::hash<uint32_t>{}(key.index) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
        hash ^= std::hash<uint32_t>{}(key.generation) + 0x9e3779b9u + (hash << 6) + (hash >> 2);

        return hash;
    }
};

template <typename THandle> AssetBrowserKey asset_browser_key(THandle handle)
{
    return {typeid(THandle), handle.index, handle.generation};
}

struct AssetBrowserCell
{
    std::string text;
    std::optional<ImVec4> color;
};

struct AssetBrowserItem
{
    AssetBrowserKey key;

    std::string name;
    std::string subtitle;
    std::string detail;

    ImVec4 status_color{};

    float preview_aspect = 1.0f;
    std::optional<ImVec4> preview_color;
    std::optional<AssetBrowserKey> preview_texture;

    std::vector<AssetBrowserCell> cells;

    bool visible = true;
};

using AssetPreviewProvider = std::function<std::optional<ImTextureID>(const AssetBrowserKey&)>;
using AssetDragSource = std::function<void(const AssetBrowserKey&)>;

class AssetBrowser
{
  public:
    void render_toolbar();

    std::optional<AssetBrowserKey> render(const std::vector<AssetBrowserItem>& items,
                                          std::initializer_list<const char*> columns,
                                          std::optional<AssetBrowserKey> selection,
                                          const AssetPreviewProvider& preview = {},
                                          const AssetDragSource& drag_source = {});

    void clear_search();
    // Each panel declares which runtime handle types it can display
    using AcceptsType = std::function<bool(std::type_index)>;
    void set_authoring(AssetAuthoringRegistry& authoring, AcceptsType accepts_type);
    std::optional<AssetBrowserKey> take_authored_asset();

  private:
    enum class ViewMode
    {
        List,
        Grid
    };

    static constexpr std::array<float, 7> thumbnail_sizes = {48.0f, 64.0f, 84.0f, 108.0f, 136.0f, 164.0f, 192.0f};

    ViewMode m_view_mode = ViewMode::Grid;

    int m_thumbnail_size_index = 2;

    std::string m_search_query;
    AssetAuthoringRegistry* m_authoring = nullptr;
    AcceptsType m_accepts_type;
    std::optional<AssetBrowserKey> m_authored_asset;
    std::optional<AssetBrowserKey> m_rename_key;
    std::string m_rename_name;
    std::string m_action_error;
    void render_context(const AssetBrowserItem& item, std::optional<AssetBrowserKey>& selection);
    void render_create_menu();
    void render_rename();

    bool is_visible(const AssetBrowserItem& item) const;

    void render_list(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                     std::optional<AssetBrowserKey>& selection, const AssetPreviewProvider& preview,
                     const AssetDragSource& drag_source);

    void render_grid(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                     std::optional<AssetBrowserKey>& selection, const AssetPreviewProvider& preview,
                     const AssetDragSource& drag_source);
};

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ASSET_BROWSER_HPP
