#ifndef OMEGA_SHADOW_ATLAS_ALLOCATOR_HPP
#define OMEGA_SHADOW_ATLAS_ALLOCATOR_HPP

#include <omega_shadows/shadows/atlas/shadow_atlas_tile.hpp>

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

namespace omega
{

struct ShadowAtlasAllocation
{
    ShadowAtlasTileHandle handle;
    ShadowAtlasTile tile;
};

class ShadowAtlasPageAllocator
{
  public:
    ShadowAtlasPageAllocator(uint32_t resolution, uint32_t min_tile_resolution, uint32_t max_tile_resolution);

    std::optional<ShadowAtlasAllocation> allocate(uint32_t resolution);

    bool release(ShadowAtlasTileHandle handle);

    std::optional<ShadowAtlasTile> tile(ShadowAtlasTileHandle handle) const;

    uint32_t resolution() const { return m_resolution; }
    uint32_t allocation_count() const { return m_allocation_count; }

    uint64_t used_area() const { return m_used_area; }
    uint64_t free_area() const;

    uint32_t largest_free_tile() const;

    bool empty() const { return m_allocation_count == 0; }

  private:
    static constexpr uint32_t invalid_index = std::numeric_limits<uint32_t>::max();

    enum class NodeState : uint8_t
    {
        Free,
        Split,
        Occupied
    };

    struct Node
    {
        uint32_t x = 0;
        uint32_t y = 0;
        uint32_t size = 0;

        uint32_t parent = invalid_index;

        std::array<uint32_t, 4> children{invalid_index, invalid_index, invalid_index, invalid_index};

        NodeState state = NodeState::Free;
    };

    struct Slot
    {
        uint32_t node = invalid_index;
        uint32_t generation = 1;
    };

    uint32_t m_resolution = 0;
    uint32_t m_min_tile_resolution = 0;
    uint32_t m_max_tile_resolution = 0;

    std::vector<Node> m_nodes;
    std::vector<uint32_t> m_free_nodes;

    std::vector<Slot> m_slots;
    std::vector<uint32_t> m_free_slots;

    uint32_t m_allocation_count = 0;
    uint64_t m_used_area = 0;

    uint32_t create_node(uint32_t x, uint32_t y, uint32_t size, uint32_t parent);
    void split_node(uint32_t index);
    uint32_t allocate_node(uint32_t index, uint32_t resolution);

    void merge_nodes(uint32_t index);

    uint32_t largest_free_node(uint32_t index) const;

    bool valid_handle(ShadowAtlasTileHandle handle) const;
};

} // namespace omega

#endif // OMEGA_SHADOW_ATLAS_ALLOCATOR_HPP
