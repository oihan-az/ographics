#ifndef OMEGA_GRAPHICS_ASSET_POOL_HPP
#define OMEGA_GRAPHICS_ASSET_POOL_HPP

#include <omega/graphics/assets/core/asset_record.hpp>
#include <limits>
#include <stdexcept>
#include <utility>
#include <memory>
#include <vector>

namespace omega::asset_detail
{

class IPool
{
  public:
    virtual ~IPool() = default;
    virtual Record* find(ErasedHandle) = 0;
    virtual const Record* find(ErasedHandle) const = 0;
    virtual bool erase(ErasedHandle) = 0;
};

template <typename THandle, typename TRecord> class Pool final : public IPool
{
    struct Slot
    {
        uint32_t generation = 0;
        std::unique_ptr<TRecord> record;
    };

  public:
    THandle insert(std::unique_ptr<TRecord> record)
    {
        uint32_t index;
        if (m_free.empty())
        {
            if (m_slots.size() >= std::numeric_limits<uint32_t>::max())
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
        record->info.id = ErasedHandle::from(handle);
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

    Record* find(ErasedHandle id) override
    {
        return id.type == typeid(THandle) ? get(THandle{id.index, id.generation}) : nullptr;
    }

    const Record* find(ErasedHandle id) const override
    {
        return id.type == typeid(THandle) ? get(THandle{id.index, id.generation}) : nullptr;
    }

    bool erase(ErasedHandle id) override
    {
        if (!find(id))
            return false;

        // Never allow generation wraparound to resurrect an old handle
        auto& slot = m_slots[id.index];
        if (slot.generation != std::numeric_limits<uint32_t>::max())
        {
            m_free.push_back(id.index);
            ++slot.generation;
        }

        slot.record.reset();
        return true;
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

  private:
    std::vector<Slot> m_slots;
    std::vector<uint32_t> m_free;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_POOL_HPP
