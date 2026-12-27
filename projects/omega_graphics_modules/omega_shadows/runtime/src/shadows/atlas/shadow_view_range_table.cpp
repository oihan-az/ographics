#include <omega_shadows/shadows/atlas/shadow_view_range_table.hpp>

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace omega
{

ShadowViewRangeTable::ShadowViewRangeTable(uint32_t initial_capacity, uint32_t maximum_capacity)
    : m_ranges(initial_capacity), m_max_capacity(maximum_capacity)
{
    if (maximum_capacity == 0 || initial_capacity > maximum_capacity)
    {
        throw std::invalid_argument("Invalid GPU shadow view range capacity");
    }
}

bool ShadowViewRangeTable::allocate_block(uint32_t count, uint32_t& offset)
{
    if (count == 0 || count > m_max_capacity)
        return false;

    // Try existing free ranges first
    if (m_ranges.allocate(count, offset))
        return true;

    const uint64_t old_capacity = m_ranges.capacity();
    if (old_capacity >= m_max_capacity)
        return false;

    // Grow geometrically, while ensuring that the newly added
    // tail alone is large enough for the requested allocation
    const uint64_t target = std::max<uint64_t>(old_capacity * 2, old_capacity + count);
    const uint32_t new_capacity = static_cast<uint32_t>(std::min<uint64_t>(target, m_max_capacity));
    if (!m_ranges.grow(new_capacity))
        return false;

    return m_ranges.allocate(count, offset);
}

std::optional<ShadowViewRange> ShadowViewRangeTable::acquire(ShadowMapType type, Entity light, uint32_t count)
{
    if (count == 0)
        return std::nullopt;

    const ShadowViewOwner key{type, light};

    auto it = m_allocations.find(key);
    if (it != m_allocations.end())
    {
        ShadowViewRange& current = it->second;

        // Nothing changed
        if (current.count == count)
            return current;

        // Shrinking can preserve the current first index
        if (count < current.count)
        {
            const uint32_t released_offset = current.first + count;
            const uint32_t released_count = current.count - count;
            if (!m_ranges.release(released_offset, released_count))
                throw std::logic_error("Shadow view range release failed");

            current.count = count;
            return current;
        }
    }

    // New allocation, or an existing allocation that must grow
    uint32_t first = 0;
    if (!allocate_block(count, first))
        return std::nullopt;

    const ShadowViewRange replacement{first, count};
    if (it != m_allocations.end())
    {
        // Allocate the replacement before freeing the old range,
        // so a failed allocation leaves the old range intact
        const ShadowViewRange previous = it->second;
        it->second = replacement;
        if (!m_ranges.release(previous.first, previous.count))
            throw std::logic_error("Shadow view range bookkeeping failed");
    }
    else
    {
        try
        {
            m_allocations.emplace(key, replacement);
        }
        catch (...)
        {
            m_ranges.release(replacement.first, replacement.count);

            throw;
        }
    }

    return replacement;
}

std::optional<ShadowViewRange> ShadowViewRangeTable::find(ShadowMapType type, Entity light) const
{
    const auto it = m_allocations.find({type, light});
    if (it == m_allocations.end())
        return std::nullopt;

    return it->second;
}

bool ShadowViewRangeTable::release(ShadowMapType type, Entity light)
{
    const auto it = m_allocations.find({type, light});
    if (it == m_allocations.end())
        return false;

    const ShadowViewRange range = it->second;
    if (!m_ranges.release(range.first, range.count))
    {
        throw std::logic_error("Shadow view range bookkeeping failed");
    }

    m_allocations.erase(it);
    return true;
}

} // namespace omega
