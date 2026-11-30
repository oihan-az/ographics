#ifndef OMEGA_SHADOW_VIEW_RANGE_TABLE_HPP
#define OMEGA_SHADOW_VIEW_RANGE_TABLE_HPP

#include <omega/core/entity/entity.hpp>
#include <omega/core/memory/range_allocator.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <unordered_map>

namespace omega
{

enum class ShadowMapType : uint8_t;

struct ShadowViewRange
{
    uint32_t first = std::numeric_limits<uint32_t>::max();
    uint32_t count = 0;

    bool is_valid() const
    {
        return first != std::numeric_limits<uint32_t>::max() && count > 0;
    }

    bool operator==(const ShadowViewRange&) const = default;
};

struct ShadowViewOwner
{
    ShadowMapType type;
    Entity light;

    bool operator==(const ShadowViewOwner&) const = default;
};

struct ShadowViewOwnerHash
{
    size_t operator()(const ShadowViewOwner& key) const
    {
        size_t hash = EntityHash{}(key.light);
        const size_t value = static_cast<uint8_t>(key.type);

        hash ^= value + size_t{0x9e3779b9} + (hash << 6) + (hash >> 2);

        return hash;
    }
};

class ShadowViewRangeTable
{
  public:
    ShadowViewRangeTable(uint32_t initial_capacity = 64, uint32_t maximum_capacity = 65536);

    std::optional<ShadowViewRange> acquire(ShadowMapType type, Entity light, uint32_t count);
    std::optional<ShadowViewRange> find(ShadowMapType type, Entity light) const;
    bool release(ShadowMapType type, Entity light);

    uint32_t capacity() const { return m_ranges.capacity(); }
    uint32_t used() const { return m_ranges.capacity() - m_ranges.available();}

  private:
    bool allocate_block(uint32_t count, uint32_t& offset);

    RangeAllocator m_ranges;
    uint32_t m_max_capacity;

    std::unordered_map<ShadowViewOwner, ShadowViewRange, ShadowViewOwnerHash> m_allocations;
};

} // namespace omega

#endif // OMEGA_SHADOW_VIEW_RANGE_TABLE_HPP