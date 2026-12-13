#ifndef OMEGA_GRAPHICS_ASSET_USAGE_CONTEXT_HPP
#define OMEGA_GRAPHICS_ASSET_USAGE_CONTEXT_HPP

#include <omega/graphics/assets/acquisition/asset_consumer.hpp>

#include <memory>
#include <unordered_map>

namespace omega
{

// A context owns recording-time references. Destroying an unsubmitted context
// releases them. A successful submission moves them to the completion tracker.
class AssetUsageContext
{
  public:
    explicit AssetUsageContext(AssetConsumer consumer = typeid(void)) : m_consumer(consumer) {}
    AssetUsageContext(const AssetUsageContext&) = delete;
    AssetUsageContext& operator=(const AssetUsageContext&) = delete;
    AssetUsageContext(AssetUsageContext&&) noexcept = default;
    AssetUsageContext& operator=(AssetUsageContext&&) noexcept = default;

    AssetConsumer consumer() const
    {
        return m_consumer;
    }

    template <typename T>
    void protect(const std::shared_ptr<T>& object)
    {
        if (object)
            m_objects.try_emplace(object.get(), object);
    }

  private:
    friend class GpuSubmissionTracker;
    std::unordered_map<const void*, std::shared_ptr<const void>> m_objects;

    AssetConsumer m_consumer = typeid(void);
};

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_USAGE_CONTEXT_HPP