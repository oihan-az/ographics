#include "gpu_scene/scene_buffers.hlsli"

// Five scalar words match scene_command_stride for both OGFX draw modes.
struct SceneIndirectCommand
{
    uint count;
    uint instance_count;
    uint first;
    uint vertex_offset_or_first_instance;
    uint first_instance_or_padding;
};

struct CommandGenerationConstants
{
    uint command_count;
    uint row_width; // Dispatched X groups times 64, in threads
};

[[vk::push_constant]] ConstantBuffer<CommandGenerationConstants> constants;

[[vk::binding(0, 1)]] StructuredBuffer<uint> command_instances;
[[vk::binding(1, 1)]] RWStructuredBuffer<SceneIndirectCommand> indirect_commands;

[numthreads(64, 1, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    const uint command_index = dispatch_id.y * constants.row_width + dispatch_id.x;
    if (command_index >= constants.command_count)
        return;

    const uint instance_index = command_instances[command_index];
    const uint geometry_index = scene_instances[instance_index].geometry_index;
    const GpuGeometry geometry = scene_geometries[geometry_index];
    const bool indexed = geometry.index_count != 0u;

    SceneIndirectCommand command;
    command.count = indexed ? geometry.index_count : geometry.vertex_count;
    command.instance_count = 1u;
    command.first = indexed ? geometry.first_index : geometry.first_vertex;
    command.vertex_offset_or_first_instance = indexed ? geometry.first_vertex : instance_index;
    command.first_instance_or_padding = indexed ? instance_index : 0u;

    indirect_commands[command_index] = command;
}
