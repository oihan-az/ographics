#ifndef OMEGA_ASSET_POOL_HPP
#define OMEGA_ASSET_POOL_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace omega
{

template <typename THandle, typename TRecord> class AssetPool
{
    struct Slot
    {
        uint32_t generation = 0;
        std::unique_ptr<TRecord> record;
    };

  public:
    THandle insert(std::unique_ptr<TRecord> record)
    {
        if (!record)
            throw std::invalid_argument("Cannot insert an empty asset record");

        uint32_t index;
        if (m_free.empty())
        {
            if (m_slots.size() >= THandle::invalid_index)
                throw std::overflow_error("Asset handle capacity exhausted");

            index = static_cast<uint32_t>(m_slots.size());
            m_slots.emplace_back();
        }
        else
        {
            index = m_free.back();
            m_free.pop_back();
        }

        auto& slot = m_slots[index];
        THandle handle{index, slot.generation};
        slot.record = std::move(record);
        return handle;
    }

    TRecord* get(THandle handle) { return const_cast<TRecord*>(std::as_const(*this).get(handle)); }

    const TRecord* get(THandle handle) const
    {
        if (!handle.is_valid() || handle.index >= m_slots.size())
            return nullptr;

        const auto& slot = m_slots[handle.index];
        return slot.generation == handle.generation ? slot.record.get() : nullptr;
    }

    bool erase(THandle handle) { return static_cast<bool>(extract(handle)); }

    std::unique_ptr<TRecord> extract(THandle handle)
    {
        if (!get(handle))
            return {};

        // Never allow generation wraparound to resurrect an old handle
        auto& slot = m_slots[handle.index];
        if (slot.generation != std::numeric_limits<uint32_t>::max())
        {
            m_free.push_back(handle.index);
            ++slot.generation;
        }

        return std::move(slot.record);
    }

    template <typename TCallback> void for_each(TCallback&& f)
    {
        for (auto& slot : m_slots)
            if (slot.record)
                f(*slot.record);
    }

    template <typename TCallback> void for_each(TCallback&& f) const
    {
        for (const auto& slot : m_slots)
            if (slot.record)
                f(std::as_const(*slot.record));
    }

    template <typename TCallback> void for_each_with_handle(TCallback&& f) const
    {
        for (std::size_t i = 0; i < m_slots.size(); ++i)
        {
            const auto& slot = m_slots[i];
            if (slot.record)
                f(THandle{static_cast<uint32_t>(i), slot.generation}, std::as_const(*slot.record));
        }
    }

  private:
    std::vector<Slot> m_slots;
    std::vector<uint32_t> m_free;
};

} // namespace omega

#endif // OMEGA_ASSET_POOL_HPP
