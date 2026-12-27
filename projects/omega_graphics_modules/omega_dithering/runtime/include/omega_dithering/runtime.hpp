#pragma once

namespace omega
{
class ComponentSerializationRegistry;
class AssetSerializationRegistry;
class GraphicsSystem;

void register_dithering_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
} // namespace omega
