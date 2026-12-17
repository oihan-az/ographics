#ifndef OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP
#define OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP

#include <omega/asset_serializer/asset_reference.hpp>

namespace omega
{

struct ComponentSerializationContext
{
    const ProjectAssetRegistry* assets = nullptr;
    // Optional writer used by an explicit save to persist new asset references
    AssetReferenceWriter write_asset = {};
};

} // namespace omega

#endif // OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP
