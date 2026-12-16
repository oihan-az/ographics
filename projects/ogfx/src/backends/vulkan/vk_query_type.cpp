#include "vk_query_type.hpp"

#include <stdexcept>

namespace ogfx
{

VkQueryType to_vk_query_type(QueryType type)
{
    switch (type)
    {
    case QueryType::Timestamp:
        return VK_QUERY_TYPE_TIMESTAMP;
    }

    throw std::invalid_argument("Unsupported query type");
}

QueryType from_vk_query_type(VkQueryType type)
{
    switch (type)
    {
    case VK_QUERY_TYPE_TIMESTAMP:
        return QueryType::Timestamp;

    default:
        throw std::invalid_argument("Unsupported Vulkan query type");
    }
}

} // namespace ogfx
