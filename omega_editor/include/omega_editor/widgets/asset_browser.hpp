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

namespace omega_editor::widgets
{

struct AssetBrowserKey
{
    std::type_index type = typeid(void);

    uint32_t index = 0;
    uint32_t generation = 0;

    bool operator==(const AssetBrowserKey&) const = default;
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

    std::vector<AssetBrowserCell> cells;

    bool visible = true;
};

using AssetPreviewProvider = std::function<std::optional<ImTextureID>(const AssetBrowserKey&)>;
using AssetDragSource = std::function<void(const AssetBrowserKey&)>;

class AssetBrowser
{
  public:
    void render_toolbar();

    void render(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                const AssetPreviewProvider& preview = {}, const AssetDragSource& drag_source = {});

    void select(const AssetBrowserKey& key);
    const std::optional<AssetBrowserKey>& selected() const;

    void clear_selection();

  private:
    enum class ViewMode
    {
        List,
        Grid
    };

    static constexpr int min_columns = 4;
    static constexpr int max_columns = 16;

    ViewMode m_view_mode = ViewMode::Grid;

    int m_grid_columns = 12;

    std::optional<AssetBrowserKey> m_selected;

    void render_list(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                     const AssetPreviewProvider& preview, const AssetDragSource& drag_source);

    void render_grid(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                     const AssetPreviewProvider& preview, const AssetDragSource& drag_source);
};

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ASSET_BROWSER_HPP