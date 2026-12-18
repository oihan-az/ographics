#ifndef OMEGA_EDITOR_ASSET_SELECTION_REGISTRY_TPP
#define OMEGA_EDITOR_ASSET_SELECTION_REGISTRY_TPP

#include <stdexcept>
#include <utility>

namespace omega_editor
{

template <typename THandle> void AssetSelectionRegistry::register_handler(AssetSelectionHandler<THandle> handler)
{
    if (!handler.is_valid || !handler.display_name || !handler.inspect)
        throw std::invalid_argument("Incomplete asset selection handler");

    AssetSelectionHandler<omega::ErasedHandle> erased{
        .is_valid = [valid = std::move(handler.is_valid)](omega::ErasedHandle id)
        { return valid(THandle{id.index, id.generation}); },
        .display_name = [name = std::move(handler.display_name)](omega::ErasedHandle id)
        { return name(THandle{id.index, id.generation}); },
        .inspect = [inspect = std::move(handler.inspect)](omega::ErasedHandle id)
        { inspect(THandle{id.index, id.generation}); },
        .navigate = {}};

    if (handler.navigate)
        erased.navigate = [navigate = std::move(handler.navigate)](omega::ErasedHandle id)
        {
            return navigate(THandle{id.index, id.generation});
        };

    register_handler(typeid(THandle), std::move(erased));
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_ASSET_SELECTION_REGISTRY_TPP
