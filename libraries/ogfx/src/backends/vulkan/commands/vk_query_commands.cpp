#include <debug.hpp>
#include <ogfx/enum_string.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/commands/query_commands.hpp>

#include <vulkan/vulkan.h>

#include "../vk_command_buffer.hpp"
#include "../vk_pipeline_stage.hpp"
#include "../vk_device_functions.hpp"

namespace ogfx
{

void CommandBuffer::reset_query_pool(const QueryPoolResetInfo& info)
{
    if (!info.query_pool)
    {
        OGFX_LOG_ERROR("Cannot reset query pool: query pool is null");
        return;
    }

    const VkQueryPool query_pool = vulkan::VulkanAccess::query_pool(*info.query_pool);
    if (query_pool == VK_NULL_HANDLE)
    {
        OGFX_LOG_ERROR("Cannot reset query pool: invalid query pool");
        return;
    }

    if (info.query_count == 0)
    {
        return;
    }

    const uint32_t pool_query_count = info.query_pool->query_count();
    if (info.first_query >= pool_query_count || info.query_count > pool_query_count - info.first_query)
    {
        OGFX_LOG_ERROR("Cannot reset query pool: invalid query range");
        return;
    }

    vkCmdResetQueryPool(vulkan::VulkanAccess::command_buffer(*this), query_pool, info.first_query, info.query_count);
}

void CommandBuffer::write_timestamp(const TimestampWriteInfo& info)
{
    if (!info.query_pool)
    {
        OGFX_LOG_ERROR("Cannot write timestamp: query pool is null");
        return;
    }

    if (info.query_pool->type() != QueryType::Timestamp)
    {
        OGFX_LOG_ERROR("Cannot write timestamp: invalid query pool type");
        return;
    }

    if (info.query >= info.query_pool->query_count())
    {
        OGFX_LOG_ERROR("Cannot write timestamp: invalid query index");
        return;
    }

    const VkQueryPool query_pool = vulkan::VulkanAccess::query_pool(*info.query_pool);
    if (query_pool == VK_NULL_HANDLE)
    {
        OGFX_LOG_ERROR("Cannot write timestamp: invalid query pool");
        return;
    }

    const VkPipelineStageFlags stage = to_vk_pipeline_stage(info.stage);
    if (stage == 0 || (stage & (stage - 1)) != 0)
    {
        OGFX_LOG_ERROR("Cannot write timestamp: expected a single pipeline stage");
        return;
    }

    vkCmdWriteTimestamp(vulkan::VulkanAccess::command_buffer(*this), static_cast<VkPipelineStageFlagBits>(stage),
                        query_pool, info.query);
}

} // namespace ogfx
