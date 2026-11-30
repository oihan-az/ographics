#include <omega/shadows/atlas/shadow_atlas_manager.hpp>

#include <algorithm>
#include <bit>
#include <stdexcept>
#include <utility>

namespace omega
{

ShadowAtlasManager::ShadowAtlasManager(const ShadowAtlasSettings& settings) : m_settings(settings)
{
    if (!std::has_single_bit(settings.resolution) || !std::has_single_bit(settings.min_tile_resolution) ||
        !std::has_single_bit(settings.max_tile_resolution) || settings.max_atlases == 0 ||
        settings.min_tile_resolution > settings.max_tile_resolution ||
        settings.max_tile_resolution > settings.resolution)
    {
        throw std::invalid_argument("Invalid shadow atlas settings");
    }
}

bool ShadowAtlasManager::valid_page(ShadowAtlasPageHandle handle) const
{
    return handle.is_valid() && handle.index < m_pages.size() &&
           m_pages[handle.index].generation == handle.generation && 
           m_pages[handle.index].allocator.has_value();
}

ShadowAtlasPageHandle ShadowAtlasManager::create_page()
{
    // Construct the allocator before modifying the page registry
    ShadowAtlasPageAllocator allocator(m_settings.resolution, m_settings.min_tile_resolution, m_settings.max_tile_resolution);

    uint32_t index;
    if (!m_free_page_indices.empty())
    {
        // Prefer the lowest available index so active pages
        // remain concentrated toward the beginning
        const auto it = std::min_element(m_free_page_indices.begin(), m_free_page_indices.end());
        index = *it;
        m_pages[index].allocator.emplace(std::move(allocator));
        m_free_page_indices.erase(it);
    }
    else
    {
        if (m_pages.size() >= std::numeric_limits<uint32_t>::max())
            throw std::length_error("Shadow atlas page index limit reached");

        index = static_cast<uint32_t>(m_pages.size());

        PageSlot slot{};
        slot.allocator.emplace(std::move(allocator));

        m_pages.push_back(std::move(slot));
    }

    ++m_page_count;

    return ShadowAtlasPageHandle{index, m_pages[index].generation};
}

std::optional<ShadowAtlasPlacement> ShadowAtlasManager::allocate(uint32_t tile_resolution)
{
    if (!std::has_single_bit(tile_resolution) || tile_resolution < m_settings.min_tile_resolution ||
        tile_resolution > m_settings.max_tile_resolution)
    {
        return std::nullopt;
    }

    // Try existing pages first
    // First-fit favors filling pages with lower indices
    for (uint32_t i = 0; i < m_pages.size(); ++i)
    {
        PageSlot& page = m_pages[i];
        if (!page.allocator.has_value())
            continue;

        ShadowAtlasPageAllocator& allocator = *page.allocator;

        // Fast rejection before attempting the allocation
        if (allocator.largest_free_tile() < tile_resolution)
            continue;

        const auto allocation = allocator.allocate(tile_resolution);
        if (!allocation)
            continue;

        return ShadowAtlasPlacement{ShadowAtlasRegionHandle{ShadowAtlasPageHandle{i, page.generation}, allocation->handle}, 
                                    allocation->tile, false};
    }

    // No existing page can fit the requested tile
    if (m_page_count >= m_settings.max_atlases)
        return std::nullopt;

    // Create a new page
    const ShadowAtlasPageHandle page = create_page();
    const auto allocation = m_pages[page.index].allocator->allocate(tile_resolution);
    if (!allocation)
    {
        destroy_empty_page(page);

        throw std::logic_error("New shadow atlas page cannot fit requested tile");
    }

    return ShadowAtlasPlacement{ShadowAtlasRegionHandle{page, allocation->handle}, allocation->tile, true};
}

bool ShadowAtlasManager::release(ShadowAtlasRegionHandle handle)
{
    if (!valid_page(handle.page))
        return false;

    return m_pages[handle.page.index].allocator->release(handle.tile);
}

std::optional<ShadowAtlasTile> ShadowAtlasManager::tile(ShadowAtlasRegionHandle handle) const
{
    if (!valid_page(handle.page))
        return std::nullopt;

    return m_pages[handle.page.index].allocator->tile(handle.tile);
}

bool ShadowAtlasManager::destroy_empty_page(ShadowAtlasPageHandle handle)
{
    if (!valid_page(handle))
        return false;

    PageSlot& page = m_pages[handle.index];

    // Never destroy a page containing live allocations
    if (!page.allocator->empty())
        return false;

    page.allocator.reset();

    --m_page_count;

    // Increment the generation before recycling the page index
    // Never allow the generation counter to wrap
    if (page.generation != std::numeric_limits<uint32_t>::max())
    {
        ++page.generation;
        m_free_page_indices.push_back(handle.index);
    }

    return true;
}

ShadowAtlasPageStats ShadowAtlasManager::make_stats(uint32_t index) const
{
    const PageSlot& page = m_pages[index];
    const ShadowAtlasPageAllocator& allocator = *page.allocator;

    return ShadowAtlasPageStats{ShadowAtlasPageHandle{index, page.generation}, allocator.allocation_count(),
                                allocator.largest_free_tile(), allocator.used_area(), allocator.free_area()};
}

std::optional<ShadowAtlasPageStats> ShadowAtlasManager::page_stats(ShadowAtlasPageHandle handle) const
{
    if (!valid_page(handle))
        return std::nullopt;

    return make_stats(handle.index);
}

std::vector<ShadowAtlasPageStats> ShadowAtlasManager::pages() const
{
    std::vector<ShadowAtlasPageStats> result;
    result.reserve(m_page_count);
    for (uint32_t i = 0; i < m_pages.size(); ++i)
    {
        if (m_pages[i].allocator.has_value())
            result.push_back(make_stats(i));
    }

    return result;
}

} // namespace omega