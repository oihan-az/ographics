#include <omega/graphics/assets/graphics_asset_usage_system.hpp>

namespace omega
{

GraphicsAssetUsageSystem::~GraphicsAssetUsageSystem()
{
    clear();
}

void GraphicsAssetUsageSystem::update()
{
    for (auto& [type, tracker] : m_trackers)
        tracker.update();

    for (const auto id : m_pending)
        m_assets.release(id);
    m_pending.clear();
}

void GraphicsAssetUsageSystem::clear()
{
    for (auto& [type, tracker] : m_trackers)
        tracker.clear();

    for (const auto id : m_pending)
        m_assets.release(id);
    m_pending.clear();
}

void GraphicsAssetUsageSystem::hold_until_update(ErasedHandle id)
{
    if (!m_pending.insert(id).second)
        return;
    if (!m_assets.retain(id))
        m_pending.erase(id);
}

} // namespace omega
