#ifndef OGFX_QUERY_POOL_HPP
#define OGFX_QUERY_POOL_HPP

#include <ogfx/query_type.hpp>

#include <cstdint>
#include <memory>

namespace ogfx
{

namespace vulkan
{
class VulkanAccess;
} // namespace vulkan

class Device;

struct QueryPoolDesc
{
    QueryType type = QueryType::Timestamp;
    uint32_t query_count = 0;
};

struct QueryPoolReadInfo
{
    uint32_t first_query = 0;
    uint32_t query_count = 0;

    uint64_t* data = nullptr;
};

class QueryPool
{
  public:
    QueryPool(const Device& device, const QueryPoolDesc& desc);
    ~QueryPool();

    QueryPool(const QueryPool&) = delete;
    QueryPool& operator=(const QueryPool&) = delete;

    QueryPool(QueryPool&&) noexcept;
    QueryPool& operator=(QueryPool&&) noexcept;

    bool read(const QueryPoolReadInfo& info) const;

    QueryType type() const
    {
        return m_desc.type;
    }
    uint32_t query_count() const
    {
        return m_desc.query_count;
    }

  private:
    friend class vulkan::VulkanAccess;

    void create();
    void destroy();

    QueryPoolDesc m_desc{};

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace ogfx

#endif // OGFX_QUERY_POOL_HPP