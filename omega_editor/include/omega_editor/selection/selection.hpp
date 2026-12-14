#ifndef OMEGA_EDITOR_SELECTION_HPP
#define OMEGA_EDITOR_SELECTION_HPP

#include <omega/core/entity/entity.hpp>
#include <omega/texture/texture_handle.hpp>
#include <omega/mesh/mesh_handle.hpp>
#include <omega/model/model_handle.hpp>

#include <omega_editor/widgets/asset_browser.hpp>

#include <utility>
#include <variant>

namespace omega_editor
{

struct MaterialSelection
{
    widgets::AssetBrowserKey key;

    bool operator==(const MaterialSelection&) const = default;
};

using Selection = std::variant<
    std::monostate,
    omega::Entity,
    omega::TextureHandle,
    MaterialSelection,
    omega::MeshHandle,
    omega::ModelHandle>;

class EditorSelection
{
  public:
    const Selection& get() const
    {
        return m_selection;
    }

    void set(Selection selection)
    {
        m_selection = std::move(selection);
    }

    void clear()
    {
        m_selection = std::monostate{};
    }

  private:
    Selection m_selection;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SELECTION_HPP