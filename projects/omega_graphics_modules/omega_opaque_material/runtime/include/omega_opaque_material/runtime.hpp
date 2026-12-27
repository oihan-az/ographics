#pragma once

namespace omega
{
class ComponentSerializationRegistry;
class AssetSerializationRegistry;
class GraphicsSystem;

void register_opaque_material_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
} // namespace omega
