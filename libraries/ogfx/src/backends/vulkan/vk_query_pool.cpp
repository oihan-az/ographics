#include <debug.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_query_pool.hpp"
#include "vk_query_type.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace ogfx
{

QueryPool::QueryPool(const Device& device, const QueryPoolDesc& desc) : m_desc(desc), m_impl(std::make_unique<Impl>())
{
    m_impl->m_device = vulkan::VulkanAccess::device(device);

    create();
}

QueryPool::~QueryPool()
{
    destroy();
}

QueryPool::QueryPool(QueryPool&&) noexcept = default;

QueryPool& QueryPool::operator=(QueryPool&& other) noexcept
{
    if (this != &other)
    {
        destroy();

        m_desc = other.m_desc;
        m_impl = std::move(other.m_impl);
    }

    return *this;
}

void QueryPool::create()
{
    OGFX_LOG("Creating query pool:");
    OGFX_LOG("  Query count: " + std::to_string(m_desc.query_count));

    if (m_desc.query_count == 0)
    {
        OGFX_LOG_ERROR("Cannot create query pool: query count is zero");
        throw std::invalid_argument("Query count must be greater than zero");
    }

    destroy();

    VkQueryPoolCreateInfo query_pool_info{};
    query_pool_info.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    query_pool_info.queryType = to_vk_query_type(m_desc.type);
    query_pool_info.queryCount = m_desc.query_count;

    if (vkCreateQueryPool(m_impl->m_device, &query_pool_info, nullptr, &m_impl->m_query_pool) != VK_SUCCESS)
    {
        m_impl->m_query_pool = VK_NULL_HANDLE;

        OGFX_LOG_ERROR("Failed to create Vulkan query pool");
        throw std::runtime_error("Failed to create Vulkan query pool");
    }

    OGFX_LOG("Vulkan query pool created");
}

void QueryPool::destroy()
{
    if (!m_impl || m_impl->m_query_pool == VK_NULL_HANDLE)
        return;

    vkDestroyQueryPool(m_impl->m_device, m_impl->m_query_pool, nullptr);

    m_impl->m_query_pool = VK_NULL_HANDLE;

    OGFX_LOG("Vulkan query pool destroyed");
}

bool QueryPool::read(const QueryPoolReadInfo& info) const
{
    if (!m_impl || m_impl->m_query_pool == VK_NULL_HANDLE)
    {
        OGFX_LOG_ERROR("Cannot read query pool: query pool is not initialized");
        throw std::runtime_error("Query pool is not initialized");
    }

    if (info.query_count == 0)
        return true;

    if (!info.data)
    {
        OGFX_LOG_ERROR("Cannot read query pool: destination is null");
        throw std::invalid_argument("Query destination is null");
    }

    if (info.first_query >= m_desc.query_count || info.query_count > m_desc.query_count - info.first_query)
    {
        OGFX_LOG_ERROR("Cannot read query pool: query range exceeds pool size");
        throw std::out_of_range("Query range exceeds pool size");
    }

    const VkResult result = vkGetQueryPoolResults(
        m_impl->m_device, m_impl->m_query_pool, info.first_query, info.query_count,
        static_cast<size_t>(info.query_count) * sizeof(uint64_t), info.data, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT
    );

    if (result == VK_NOT_READY)
        return false;

    if (result != VK_SUCCESS)
    {
        OGFX_LOG_ERROR("Failed to retrieve Vulkan query pool results");
        throw std::runtime_error("Failed to retrieve Vulkan query pool results");
    }

    return true;
}

} // namespace ogfx