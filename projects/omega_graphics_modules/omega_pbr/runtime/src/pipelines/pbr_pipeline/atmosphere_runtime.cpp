#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>

namespace omega
{

// The PBR pipeline owns the settings. This module has no ECS types to register
void register_atmosphere_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&) {}

} // namespace omega
