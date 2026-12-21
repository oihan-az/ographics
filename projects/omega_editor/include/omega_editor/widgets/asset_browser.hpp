#ifndef OMEGA_EDITOR_ASSET_BROWSER_HPP
#define OMEGA_EDITOR_ASSET_BROWSER_HPP

#include <imgui.h>
#include <omega_editor/icons/icons.hpp>
#include <omega/core/erased_handle.hpp>

#include <cstdint>
#include <functional>
#include <span>
#include <optional>
#include <string>
#include <string_view>
#include <typeindex>
#include <vector>
#include <utility>
#include <array>

namespace omega_editor
{
class AssetAuthoringRegistry;
} // namespace omega_editor

namespace omega_editor::widgets
{

using AssetBrowserKey = omega::ErasedHandle;
using AssetBrowserKeyHash = omega::ErasedHandleHash;

inline AssetBrowserKey asset_browser_key(omega::ErasedHandle id)
{
    return id;
}

template <typename THandle> AssetBrowserKey asset_browser_key(THandle handle)
{
    return omega::ErasedHandle::from(handle);
}

struct AssetBrowserCell
{
    std::string text;
    std::optional<ImVec4> color;
};

using AssetBrowserColumns = std::span<const char* const>;

struct AssetBrowserItem
{
    AssetBrowserKey key;

    std::string name;
    std::string subtitle;
    std::string detail;

    ImVec4 status_color{};

    float preview_aspect = 1.0f;

    std::vector<AssetBrowserCell> cells;

    AssetBrowserColumns detail_columns;
    std::vector<AssetBrowserCell> summary_cells;
    icons::DrawIcon icon = nullptr;
    bool show_handle = true;
    bool has_context = false;
    bool visible = true;
};

struct AssetPreview
{
    std::optional<ImTextureID> texture;
    std::optional<ImVec4> tint;
};

using AssetPreviewProvider = std::function<AssetPreview(const AssetBrowserItem&)>;
using AssetDragSource = std::function<void(const AssetBrowserKey&)>;

class AssetBrowser
{
  public:
    void render_toolbar();
    bool is_list_view() const { return m_view_mode == ViewMode::List; }

    std::optional<AssetBrowserKey> render(const std::vector<AssetBrowserItem>& items, AssetBrowserColumns columns,
                                          std::optional<AssetBrowserKey> selection,
                                          const AssetPreviewProvider& preview = {},
                                          const AssetDragSource& drag_source = {});

    using ItemDetails = std::function<void(AssetBrowserItem&, bool)>;
    void set_item_details(ItemDetails details) { m_item_details = std::move(details); }
    void clear_search();
    std::optional<AssetBrowserKey> dragged_asset() const;
    using ItemAction = std::function<void(const AssetBrowserKey&)>;
    void set_item_actions(ItemAction activate, ItemAction context);
    using AssetCategory = std::function<std::string_view(std::type_index)>;
    void set_authoring(AssetAuthoringRegistry& authoring, AssetCategory category);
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
    AssetCategory m_category;
    std::optional<AssetBrowserKey> m_authored_asset;
    std::optional<AssetBrowserKey> m_delete_key;
    std::string m_delete_block_reason;
    std::optional<AssetBrowserKey> m_rename_key;
    std::string m_rename_name;
    std::string m_action_error;
    ImGuiID m_drag_source_id = 0;
    std::optional<AssetBrowserKey> m_dragged_asset;
    ItemAction m_activate;
    ItemAction m_context;
    ItemDetails m_item_details;
    void render_item_actions(const AssetBrowserItem& item, const AssetDragSource& drag_source);
    void render_context(const AssetBrowserItem& item, std::optional<AssetBrowserKey>& selection);
    void render_create_menu();
    void render_rename();

    bool is_visible(const AssetBrowserItem& item) const;

    void render_list(std::span<const AssetBrowserItem* const> items, AssetBrowserColumns columns,
                     std::optional<AssetBrowserKey>& selection, const AssetPreviewProvider& preview,
                     const AssetDragSource& drag_source);

    void render_grid(std::span<const AssetBrowserItem* const> items, AssetBrowserColumns columns,
                     std::optional<AssetBrowserKey>& selection, const AssetPreviewProvider& preview,
                     const AssetDragSource& drag_source);
};

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ASSET_BROWSER_HPP
