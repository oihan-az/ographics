#ifndef OMEGA_EDITOR_SELECTION_HPP
#define OMEGA_EDITOR_SELECTION_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega/core/erased_handle.hpp>

#include <optional>
#include <utility>
#include <variant>

namespace omega_editor
{

using Selection = std::variant<std::monostate, omega::Entity, omega::ErasedHandle>;

class EditorSelection
{
  public:
    const Selection& get() const { return m_selection; }

    void set(Selection selection) { m_selection = std::move(selection); }

    void select_asset(omega::ErasedHandle id) { set(id); }

    template <typename THandle> void select_asset(THandle handle) { select_asset(omega::ErasedHandle::from(handle)); }

    const omega::ErasedHandle* asset() const { return std::get_if<omega::ErasedHandle>(&m_selection); }

    template <typename THandle> std::optional<THandle> asset() const
    {
        const auto* id = asset();
        if (!id || id->type != typeid(THandle))
            return std::nullopt;

        return THandle{id->index, id->generation};
    }

    void clear() { m_selection = std::monostate{}; }

  private:
    Selection m_selection;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SELECTION_HPP
