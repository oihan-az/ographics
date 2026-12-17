#include <omega/component_serializer/component_serialization_registry.hpp>
#include <omega/component_serializer/register_component_serializers.hpp>

#include <omega/component_serializer/serializers/atmosphere_serializer.hpp>
#include <omega/component_serializer/serializers/directional_light_serializer.hpp>
#include <omega/component_serializer/serializers/directional_shadow_serializer.hpp>
#include <omega/component_serializer/serializers/name_serializer.hpp>
#include <omega/component_serializer/serializers/pbr_opaque_renderable_serializer.hpp>
#include <omega/component_serializer/serializers/shadow_caster_serializer.hpp>
#include <omega/component_serializer/serializers/orthogonal_camera_serializer.hpp>
#include <omega/component_serializer/serializers/perspective_camera_serializer.hpp>
#include <omega/component_serializer/serializers/point_light_serializer.hpp>
#include <omega/component_serializer/serializers/point_shadow_serializer.hpp>
#include <omega/component_serializer/serializers/spot_light_serializer.hpp>
#include <omega/component_serializer/serializers/spot_shadow_serializer.hpp>
#include <omega/component_serializer/serializers/transform_serializer.hpp>

#include <omega/atmosphere/atmosphere.hpp>
#include <omega/camera/camera.hpp>
#include <omega/core/name/name.hpp>
#include <omega/lighting/directional_light.hpp>
#include <omega/lighting/point_light.hpp>
#include <omega/lighting/spot_light.hpp>
#include <omega/shadows/directional_shadow.hpp>
#include <omega/shadows/point_shadow.hpp>
#include <omega/shadows/spot_shadow.hpp>
#include <omega/transform/transform.hpp>

namespace omega
{

void register_component_serializers(ComponentSerializationRegistry& registry)
{
    registry.register_component<PbrOpaqueRenderable>("omega.pbr_opaque_renderable", 1, serialize_pbr_opaque_renderable,
                                                     deserialize_pbr_opaque_renderable);
    registry.register_component<ShadowCaster>("omega.shadow_caster", 1, serialize_shadow_caster,
                                              deserialize_shadow_caster);
    registry.register_component<Name>("omega.name", 1, serialize_name, deserialize_name);
    registry.register_component<Transform>("omega.transform", 1, serialize_transform, deserialize_transform);
    registry.register_component<PerspectiveCamera>("omega.perspective_camera", 1, serialize_perspective_camera,
                                                   deserialize_perspective_camera);
    registry.register_component<OrthogonalCamera>("omega.orthogonal_camera", 1, serialize_orthogonal_camera,
                                                  deserialize_orthogonal_camera);
    registry.register_component<DirectionalLight>("omega.directional_light", 1, serialize_directional_light,
                                                  deserialize_directional_light);
    registry.register_component<PointLight>("omega.point_light", 1, serialize_point_light, deserialize_point_light);
    registry.register_component<SpotLight>("omega.spot_light", 1, serialize_spot_light, deserialize_spot_light);
    registry.register_component<Atmosphere>("omega.atmosphere", 1, serialize_atmosphere, deserialize_atmosphere);
    registry.register_component<DirectionalShadow>("omega.directional_shadow", 1, serialize_directional_shadow,
                                                   deserialize_directional_shadow);
    registry.register_component<PointShadow>("omega.point_shadow", 1, serialize_point_shadow, deserialize_point_shadow);
    registry.register_component<SpotShadow>("omega.spot_shadow", 1, serialize_spot_shadow, deserialize_spot_shadow);
}

} // namespace omega
