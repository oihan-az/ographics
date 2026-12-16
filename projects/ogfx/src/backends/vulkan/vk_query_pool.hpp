#ifndef OGFX_VK_QUERY_POOL_HPP
#define OGFX_VK_QUERY_POOL_HPP

#include <ogfx/query_pool.hpp>

#include <vulkan/vulkan.h>

namespace ogfx
{

struct QueryPool::Impl
{
    VkDevice m_device = VK_NULL_HANDLE;
    VkQueryPool m_query_pool = VK_NULL_HANDLE;
};

} // namespace ogfx

#endif // OGFX_VK_QUERY_POOL_HPP
