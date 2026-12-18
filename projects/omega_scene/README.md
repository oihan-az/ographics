# Omega Scene

Omega Scene provides scene membership and files, prefab capture and instantiation, and the shared Name and Transform components. It can be used by CPU-only tools with ECS, Assets, Serialization, and Core.

Register Name and Transform with `register_name_serializer` and `register_transform_serializer`. Applications provide their own component serializers and control the ECS update order. The prefab persistence adapter registers separately through `register_prefab_asset_serializer`.

Configure the workspace with `-DOGRAPHICS_MODULE=omega_scene -DOMEGA_SCENE_BUILD_TESTS=ON` to build the standalone tests.
