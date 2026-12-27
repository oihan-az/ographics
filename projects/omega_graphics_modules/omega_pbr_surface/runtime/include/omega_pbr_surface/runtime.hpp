#pragma once

namespace omega
{
class ComponentSerializationRegistry;
class AssetSerializationRegistry;
class GraphicsSystem;

void register_pbr_surface_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
void register_pbr_surface_component_serializers(ComponentSerializationRegistry& registry);
} // namespace omega
