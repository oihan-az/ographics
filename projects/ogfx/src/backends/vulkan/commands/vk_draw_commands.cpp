#include <debug.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/commands/draw_commands.hpp>

#include <vulkan/vulkan.h>

#include "../vk_command_buffer.hpp"

#include <cstddef>
#include <type_traits>

namespace ogfx
{

// Non-indexed indirect command layout
static_assert(std::is_standard_layout_v<DrawInfo>);
static_assert(std::is_trivially_copyable_v<DrawInfo>);

static_assert(sizeof(DrawInfo) == sizeof(VkDrawIndirectCommand));

static_assert(offsetof(DrawInfo, vertex_count) == offsetof(VkDrawIndirectCommand, vertexCount));
static_assert(offsetof(DrawInfo, instance_count) == offsetof(VkDrawIndirectCommand, instanceCount));
static_assert(offsetof(DrawInfo, first_vertex) == offsetof(VkDrawIndirectCommand, firstVertex));
static_assert(offsetof(DrawInfo, first_instance) == offsetof(VkDrawIndirectCommand, firstInstance));

// Indexed indirect command layout
static_assert(std::is_standard_layout_v<DrawIndexedInfo>);
static_assert(std::is_trivially_copyable_v<DrawIndexedInfo>);

static_assert(sizeof(DrawIndexedInfo) == sizeof(VkDrawIndexedIndirectCommand));

static_assert(offsetof(DrawIndexedInfo, index_count) == offsetof(VkDrawIndexedIndirectCommand, indexCount));
static_assert(offsetof(DrawIndexedInfo, instance_count) == offsetof(VkDrawIndexedIndirectCommand, instanceCount));
static_assert(offsetof(DrawIndexedInfo, first_index) == offsetof(VkDrawIndexedIndirectCommand, firstIndex));
static_assert(offsetof(DrawIndexedInfo, vertex_offset) == offsetof(VkDrawIndexedIndirectCommand, vertexOffset));
static_assert(offsetof(DrawIndexedInfo, first_instance) == offsetof(VkDrawIndexedIndirectCommand, firstInstance));

static_assert(std::is_same_v<decltype(DrawIndexedInfo::vertex_offset), int32_t>);

void CommandBuffer::draw(const DrawInfo& draw_info)
{
    OGFX_LOG("Drawing:");
    OGFX_LOG("  Vertex count: " + std::to_string(draw_info.vertex_count));
    OGFX_LOG("  Instance count: " + std::to_string(draw_info.instance_count));
    OGFX_LOG("  First vertex: " + std::to_string(draw_info.first_vertex));
    OGFX_LOG("  First instance: " + std::to_string(draw_info.first_instance));

    vkCmdDraw(m_impl->m_command_buffer, draw_info.vertex_count, draw_info.instance_count, draw_info.first_vertex,
              draw_info.first_instance);

    OGFX_LOG("Draw recorded");
}

void CommandBuffer::draw_indexed(const DrawIndexedInfo& draw_info)
{
    OGFX_LOG("Drawing indexed:");
    OGFX_LOG("  Index count: " + std::to_string(draw_info.index_count));
    OGFX_LOG("  Instance count: " + std::to_string(draw_info.instance_count));
    OGFX_LOG("  First index: " + std::to_string(draw_info.first_index));
    OGFX_LOG("  Vertex offset: " + std::to_string(draw_info.vertex_offset));
    OGFX_LOG("  First instance: " + std::to_string(draw_info.first_instance));

    vkCmdDrawIndexed(m_impl->m_command_buffer, draw_info.index_count, draw_info.instance_count, draw_info.first_index,
                     draw_info.vertex_offset, draw_info.first_instance);

    OGFX_LOG("Indexed draw recorded");
}

namespace
{

void log_indirect_draw(const DrawIndirectInfo& draw_info)
{
    OGFX_LOG("  Offset: " + std::to_string(draw_info.offset));
    OGFX_LOG("  Draw count: " + std::to_string(draw_info.draw_count));
    OGFX_LOG("  Stride: " + std::to_string(draw_info.stride));
}

} // namespace

void CommandBuffer::draw_indirect(const DrawIndirectInfo& draw_info)
{
    OGFX_LOG("Drawing indirect:");
    log_indirect_draw(draw_info);

    VkBuffer buffer = vulkan::VulkanAccess::buffer(*draw_info.buffer);
    VkDeviceSize offset = static_cast<VkDeviceSize>(draw_info.offset);

    vkCmdDrawIndirect(m_impl->m_command_buffer, buffer, offset, draw_info.draw_count, draw_info.stride);

    OGFX_LOG("Indirect draw recorded");
}

void CommandBuffer::draw_indexed_indirect(const DrawIndirectInfo& draw_info)
{
    OGFX_LOG("Drawing indexed indirect:");
    log_indirect_draw(draw_info);

    VkBuffer buffer = vulkan::VulkanAccess::buffer(*draw_info.buffer);
    VkDeviceSize offset = static_cast<VkDeviceSize>(draw_info.offset);

    vkCmdDrawIndexedIndirect(m_impl->m_command_buffer, buffer, offset, draw_info.draw_count, draw_info.stride);

    OGFX_LOG("Indexed indirect draw recorded");
}

} // namespace ogfx
