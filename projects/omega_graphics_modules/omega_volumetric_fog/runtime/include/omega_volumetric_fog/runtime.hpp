#pragma once

namespace omega
{
class ComponentSerializationRegistry;
class AssetSerializationRegistry;
class GraphicsSystem;

void register_volumetric_fog_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
} // namespace omega
