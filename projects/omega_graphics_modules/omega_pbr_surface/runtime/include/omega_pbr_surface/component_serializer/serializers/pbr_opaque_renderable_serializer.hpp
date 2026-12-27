#ifndef OMEGA_PBR_OPAQUE_RENDERABLE_SERIALIZER_HPP
#define OMEGA_PBR_OPAQUE_RENDERABLE_SERIALIZER_HPP

#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>
#include <omega_serialization/component/component_serialization_context.hpp>

#include <nlohmann/json.hpp>

namespace omega
{

class ComponentSerializationRegistry;

nlohmann::json serialize_pbr_opaque_renderable(const PbrOpaqueRenderable& value,
                                               const ComponentSerializationContext& context);
PbrOpaqueRenderable deserialize_pbr_opaque_renderable(const nlohmann::json& data,
                                                      const ComponentSerializationContext& context);

void register_pbr_opaque_renderable_serializer(ComponentSerializationRegistry& registry);

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_RENDERABLE_SERIALIZER_HPP
