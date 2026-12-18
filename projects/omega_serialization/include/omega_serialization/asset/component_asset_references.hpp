#ifndef OMEGA_COMPONENT_ASSET_REFERENCES_HPP
#define OMEGA_COMPONENT_ASSET_REFERENCES_HPP

#include <omega_serialization/asset/persistent_asset_registry.hpp>
#include <omega_serialization/component/component_serialization_context.hpp>

namespace omega
{

// The registry must outlive the context and its reference callbacks
inline ComponentSerializationContext make_component_serialization_context(const PersistentAssetRegistry& registry)
{
    return {.write_asset = registry.reference_writer(), .read_asset = registry.reference_reader()};
}

} // namespace omega

#endif // OMEGA_COMPONENT_ASSET_REFERENCES_HPP
