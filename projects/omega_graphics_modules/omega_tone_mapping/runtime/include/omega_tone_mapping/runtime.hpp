#pragma once

namespace omega
{
class ComponentSerializationRegistry;
class AssetSerializationRegistry;
class GraphicsSystem;

void register_tone_mapping_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);
} // namespace omega
