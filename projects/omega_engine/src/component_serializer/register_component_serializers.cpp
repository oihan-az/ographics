#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega/component_serializer/register_component_serializers.hpp>
#include <omega_scene/name/name_serializer.hpp>
#include <omega_scene/prefab/prefab_connection.hpp>
#include <omega_graphics/component_serializer/serializers/orthogonal_camera_serializer.hpp>
#include <omega_graphics/component_serializer/serializers/perspective_camera_serializer.hpp>
#include <omega_scene/transform/transform_serializer.hpp>
#include <omega_graphics/camera/camera.hpp>

namespace omega
{

void register_component_serializers(ComponentSerializationRegistry& registry)
{
    register_name_serializer(registry);
    register_transform_serializer(registry);
    register_prefab_connection_serializers(registry);
    registry.register_component<PerspectiveCamera>("omega.perspective_camera", 1, serialize_perspective_camera,
                                                   deserialize_perspective_camera);
    registry.register_component<OrthogonalCamera>("omega.orthogonal_camera", 1, serialize_orthogonal_camera,
                                                  deserialize_orthogonal_camera);
}

} // namespace omega
