#ifndef OMEGA_PBR_OPAQUE_RENDERABLE_SERIALIZER_HPP
#define OMEGA_PBR_OPAQUE_RENDERABLE_SERIALIZER_HPP

#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega_serialization/component/component_serialization_context.hpp>

#include <nlohmann/json.hpp>

namespace omega
{

nlohmann::json serialize_pbr_opaque_renderable(const PbrOpaqueRenderable& value,
                                               const ComponentSerializationContext& context);
PbrOpaqueRenderable deserialize_pbr_opaque_renderable(const nlohmann::json& data,
                                                      const ComponentSerializationContext& context);

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_RENDERABLE_SERIALIZER_HPP
