#ifndef OMEGA_RUNTIME_MODULE_HPP
#define OMEGA_RUNTIME_MODULE_HPP

#include <span>
#include <string_view>

namespace omega
{

class AssetSerializationRegistry;
class ComponentSerializationRegistry;
class GraphicsSystem;

struct RuntimeModule
{
    std::string_view id;
    void (*register_types)(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&) = nullptr;
};

void register_runtime_modules(std::span<const RuntimeModule> modules,
                              ComponentSerializationRegistry& component_serializers,
                              AssetSerializationRegistry& asset_serializers, GraphicsSystem& graphics);

} // namespace omega

#endif // OMEGA_RUNTIME_MODULE_HPP
