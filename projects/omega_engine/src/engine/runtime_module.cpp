#include <omega/engine/runtime_module.hpp>

#include <stdexcept>
#include <string>
#include <unordered_set>

namespace omega
{

void register_runtime_modules(std::span<const RuntimeModule> modules, const RuntimeRegistrationContext& context)
{
    std::unordered_set<std::string_view> ids;
    for (const auto& module : modules)
    {
        if (module.id.empty() || !module.register_types)
            throw std::invalid_argument("Invalid runtime module registration");
        if (!ids.insert(module.id).second)
            throw std::invalid_argument("Duplicate runtime module: " + std::string(module.id));
    }

    for (const auto& module : modules)
        module.register_types(context);
}

} // namespace omega
