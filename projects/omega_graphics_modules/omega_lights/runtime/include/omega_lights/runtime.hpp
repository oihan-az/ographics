#pragma once

namespace omega
{
class ComponentSerializationRegistry;
class AssetSerializationRegistry;
class GraphicsSystem;

void register_lights_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_lights_component_serializers(ComponentSerializationRegistry& registry);
} // namespace omega
