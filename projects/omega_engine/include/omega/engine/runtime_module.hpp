#ifndef OMEGA_RUNTIME_MODULE_HPP
#define OMEGA_RUNTIME_MODULE_HPP

#include <span>
#include <string_view>

namespace omega
{

class AssetSerializationRegistry;
class ComponentSerializationRegistry;
class GraphicsSystem;

struct RuntimeRegistrationContext
{
    ComponentSerializationRegistry& component_serializers;
    AssetSerializationRegistry& asset_serializers;
    GraphicsSystem& graphics;
};

struct RuntimeModule
{
    std::string_view id;
    void (*register_types)(const RuntimeRegistrationContext&) = nullptr;
};

void register_runtime_modules(std::span<const RuntimeModule> modules, const RuntimeRegistrationContext& context);

} // namespace omega

#endif // OMEGA_RUNTIME_MODULE_HPP
