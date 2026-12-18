#ifndef OMEGA_EDITOR_ASSET_SELECTION_REGISTRY_HPP
#define OMEGA_EDITOR_ASSET_SELECTION_REGISTRY_HPP

#include <omega/core/erased_handle.hpp>

#include <functional>
#include <map>
#include <string>
#include <typeindex>

namespace omega_editor
{

template <typename THandle> struct AssetSelectionHandler
{
    std::function<bool(THandle)> is_valid;
    std::function<std::string(THandle)> display_name;
    std::function<void(THandle)> inspect;
    std::function<bool(THandle)> navigate;
};

class AssetSelectionRegistry
{
  public:
    // The erased overload allows registries (such as material editors) to
    // register types discovered at runtime
    void register_handler(std::type_index type, AssetSelectionHandler<omega::ErasedHandle> handler);

    template <typename THandle> void register_handler(AssetSelectionHandler<THandle> handler);

    bool is_valid(omega::ErasedHandle id) const;
    std::string display_name(omega::ErasedHandle id) const;
    bool inspect(omega::ErasedHandle id) const;
    bool navigate(omega::ErasedHandle id) const;

  private:
    const AssetSelectionHandler<omega::ErasedHandle>* find(omega::ErasedHandle id) const;

    std::map<std::type_index, AssetSelectionHandler<omega::ErasedHandle>> m_handlers;
};

} // namespace omega_editor

#include <omega_editor/selection/asset_selection_registry.tpp>

#endif // OMEGA_EDITOR_ASSET_SELECTION_REGISTRY_HPP
