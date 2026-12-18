#ifndef OMEGA_PBR_RUNTIME_MODULE_HPP
#define OMEGA_PBR_RUNTIME_MODULE_HPP

#include <omega/engine/runtime_module.hpp>

namespace omega
{

RuntimeModule pbr_runtime_module();
void register_pbr_component_serializers(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_PBR_RUNTIME_MODULE_HPP
