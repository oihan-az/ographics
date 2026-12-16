#ifndef OGFX_VK_QUERY_TYPE_HPP
#define OGFX_VK_QUERY_TYPE_HPP

#include <ogfx/query_type.hpp>

#include <vulkan/vulkan.h>

namespace ogfx
{

VkQueryType to_vk_query_type(QueryType type);
QueryType from_vk_query_type(VkQueryType type);

} // namespace ogfx

#endif // OGFX_VK_QUERY_TYPE_HPP
