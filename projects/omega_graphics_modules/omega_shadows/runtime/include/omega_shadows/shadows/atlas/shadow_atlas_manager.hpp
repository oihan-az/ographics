#ifndef OMEGA_SHADOW_ATLAS_MANAGER_HPP
#define OMEGA_SHADOW_ATLAS_MANAGER_HPP

#include <omega_shadows/shadows/atlas/shadow_atlas.hpp>
#include <omega_shadows/shadows/atlas/shadow_atlas_allocator.hpp>
#include <omega_shadows/shadows/atlas/shadow_atlas_tile.hpp>
#include <omega_shadows/shadows/atlas/shadow_atlas_page.hpp>

#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

namespace omega
{

struct ShadowAtlasRegionHandle
{
    ShadowAtlasPageHandle page;
    ShadowAtlasTileHandle tile;

    bool is_valid() const { return page.is_valid() && tile.is_valid(); }
};

struct ShadowAtlasPlacement
{
    ShadowAtlasRegionHandle handle;
    ShadowAtlasTile tile;

    bool page_created = false;
};

struct ShadowAtlasPageStats
{
    ShadowAtlasPageHandle page;

    uint32_t allocation_count = 0;
    uint32_t largest_free_tile = 0;

    uint64_t used_area = 0;
    uint64_t free_area = 0;
};

class ShadowAtlasManager
{
  public:
    explicit ShadowAtlasManager(const ShadowAtlasSettings& settings);

    std::optional<ShadowAtlasPlacement> allocate(uint32_t tile_resolution);
    bool release(ShadowAtlasRegionHandle handle);
    std::optional<ShadowAtlasPlacement> relocate_to_lower_page(ShadowAtlasRegionHandle handle);

    std::optional<ShadowAtlasTile> tile(ShadowAtlasRegionHandle handle) const;

    bool destroy_empty_page(ShadowAtlasPageHandle page);

    std::optional<ShadowAtlasPageStats> page_stats(ShadowAtlasPageHandle page) const;
    std::vector<ShadowAtlasPageStats> pages() const;

    uint32_t page_count() const { return m_page_count; }
    const ShadowAtlasSettings& settings() const { return m_settings; }

    uint32_t page_budget() const { return m_page_budget; }
    bool set_page_budget(uint32_t budget);

  private:
    struct PageSlot
    {
        std::optional<ShadowAtlasPageAllocator> allocator;
        uint32_t generation = 1;
    };

    ShadowAtlasSettings m_settings;
    uint32_t m_page_budget;

    std::vector<PageSlot> m_pages;
    std::vector<uint32_t> m_free_page_indices;

    uint32_t m_page_count = 0;

    bool valid_page(ShadowAtlasPageHandle handle) const;

    ShadowAtlasPageHandle create_page();

    ShadowAtlasPageStats make_stats(uint32_t index) const;
};

} // namespace omega

#endif // OMEGA_SHADOW_ATLAS_MANAGER_HPP
