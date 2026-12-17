#ifndef OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP
#define OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP

namespace omega
{

class ProjectAssetRegistry;

struct ComponentSerializationContext
{
    const ProjectAssetRegistry* assets = nullptr;
};

} // namespace omega

#endif // OMEGA_COMPONENT_SERIALIZATION_CONTEXT_HPP
