#include "vk_pipeline_stage.hpp"

namespace ogfx
{

VkPipelineStageFlags to_vk_pipeline_stage(PipelineStage stage)
{
    VkPipelineStageFlags flags = 0;

    if (has_flag(stage, PipelineStage::TopOfPipe))
        flags |= VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;

    if (has_flag(stage, PipelineStage::DrawIndirect))
        flags |= VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT;

    if (has_flag(stage, PipelineStage::VertexInput))
        flags |= VK_PIPELINE_STAGE_VERTEX_INPUT_BIT;

    if (has_flag(stage, PipelineStage::VertexShader))
        flags |= VK_PIPELINE_STAGE_VERTEX_SHADER_BIT;

    if (has_flag(stage, PipelineStage::FragmentShader))
        flags |= VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;

    if (has_flag(stage, PipelineStage::ColorAttachmentOutput))
        flags |= VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    if (has_flag(stage, PipelineStage::ComputeShader))
        flags |= VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;

    if (has_flag(stage, PipelineStage::Transfer))
        flags |= VK_PIPELINE_STAGE_TRANSFER_BIT;

    if (has_flag(stage, PipelineStage::BottomOfPipe))
        flags |= VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;

    if (has_flag(stage, PipelineStage::EarlyFragmentTests))
        flags |= VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;

    if (has_flag(stage, PipelineStage::LateFragmentTests))
        flags |= VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;

    if (has_flag(stage, PipelineStage::AllCommands))
        flags |= VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;

    if (has_flag(stage, PipelineStage::AccelerationStructureBuild))
        flags |= VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;

    if (has_flag(stage, PipelineStage::RayTracingShader))
        flags |= VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR;

    return flags;
}

PipelineStage from_vk_pipeline_stage(VkPipelineStageFlags flags)
{
    PipelineStage stage = PipelineStage::None;

    if (flags & VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT)
        stage = stage | PipelineStage::TopOfPipe;

    if (flags & VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT)
        stage = stage | PipelineStage::DrawIndirect;

    if (flags & VK_PIPELINE_STAGE_VERTEX_INPUT_BIT)
        stage = stage | PipelineStage::VertexInput;

    if (flags & VK_PIPELINE_STAGE_VERTEX_SHADER_BIT)
        stage = stage | PipelineStage::VertexShader;

    if (flags & VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT)
        stage = stage | PipelineStage::FragmentShader;

    if (flags & VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT)
        stage = stage | PipelineStage::ColorAttachmentOutput;

    if (flags & VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT)
        stage = stage | PipelineStage::ComputeShader;

    if (flags & VK_PIPELINE_STAGE_TRANSFER_BIT)
        stage = stage | PipelineStage::Transfer;

    if (flags & VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT)
        stage = stage | PipelineStage::BottomOfPipe;

    if (flags & VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT)
        stage = stage | PipelineStage::EarlyFragmentTests;

    if (flags & VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT)
        stage = stage | PipelineStage::LateFragmentTests;

    if (flags & VK_PIPELINE_STAGE_ALL_COMMANDS_BIT)
        stage = stage | PipelineStage::AllCommands;

    if (flags & VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR)
        stage = stage | PipelineStage::AccelerationStructureBuild;

    if (flags & VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR)
        stage = stage | PipelineStage::RayTracingShader;

    return stage;
}

} // namespace ogfx
