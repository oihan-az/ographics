#pragma once

namespace omega
{
class ComponentSerializationRegistry;
class AssetSerializationRegistry;
class GraphicsSystem;

void register_shadows_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_shadows_component_serializers(ComponentSerializationRegistry& registry);
} // namespace omega
