#ifndef OMEGA_GRAPHICS_ASSET_POOL_HPP
#define OMEGA_GRAPHICS_ASSET_POOL_HPP

#include <omega_graphics/assets/core/asset_record.hpp>
#include <omega_assets/asset_pool.hpp>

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
  public:
    THandle insert(std::unique_ptr<TRecord> record)
    {
        const THandle handle = m_records.insert(std::move(record));
        m_records.get(handle)->info.id = ErasedHandle::from(handle);
        return handle;
    }

    TRecord* get(THandle handle) { return m_records.get(handle); }
    const TRecord* get(THandle handle) const { return m_records.get(handle); }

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
        return id.type == typeid(THandle) && m_records.erase(THandle{id.index, id.generation});
    }

    template <typename TCallback> void for_each(TCallback&& f) { m_records.for_each(std::forward<TCallback>(f)); }

    template <typename TCallback> void for_each(TCallback&& f) const { m_records.for_each(std::forward<TCallback>(f)); }

  private:
    AssetPool<THandle, TRecord> m_records;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_POOL_HPP
