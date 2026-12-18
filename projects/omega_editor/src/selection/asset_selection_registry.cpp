#include <omega_editor/selection/asset_selection_registry.hpp>

#include <stdexcept>
#include <utility>

namespace omega_editor
{

void AssetSelectionRegistry::register_handler(std::type_index type, AssetSelectionHandler<omega::ErasedHandle> handler)
{
    if (type == typeid(void) || !handler.is_valid || !handler.display_name || !handler.inspect)
        throw std::invalid_argument("Invalid asset selection handler");

    if (!m_handlers.emplace(type, std::move(handler)).second)
        throw std::invalid_argument("Duplicate asset selection handler");
}

const AssetSelectionHandler<omega::ErasedHandle>* AssetSelectionRegistry::find(omega::ErasedHandle id) const
{
    const auto it = m_handlers.find(id.type);
    return it == m_handlers.end() ? nullptr : &it->second;
}

bool AssetSelectionRegistry::is_valid(omega::ErasedHandle id) const
{
    const auto* handler = find(id);
    return handler && handler->is_valid(id);
}

std::string AssetSelectionRegistry::display_name(omega::ErasedHandle id) const
{
    const auto* handler = find(id);
    return handler && handler->is_valid(id) ? handler->display_name(id) : std::string{};
}

bool AssetSelectionRegistry::inspect(omega::ErasedHandle id) const
{
    const auto* handler = find(id);
    if (!handler || !handler->is_valid(id))
        return false;

    handler->inspect(id);
    return true;
}

bool AssetSelectionRegistry::navigate(omega::ErasedHandle id) const
{
    const auto* handler = find(id);
    return handler && handler->navigate && handler->is_valid(id) && handler->navigate(id);
}

} // namespace omega_editor
