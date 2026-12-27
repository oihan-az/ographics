#include <omega_shadows/shadows/atlas/shadow_atlas_allocator.hpp>

#include <algorithm>
#include <bit>
#include <stdexcept>

namespace omega
{

ShadowAtlasPageAllocator::ShadowAtlasPageAllocator(uint32_t resolution, uint32_t min_tile_resolution,
                                                   uint32_t max_tile_resolution)
    : m_resolution(resolution), m_min_tile_resolution(min_tile_resolution), m_max_tile_resolution(max_tile_resolution)
{
    if (!std::has_single_bit(resolution) || !std::has_single_bit(min_tile_resolution) ||
        !std::has_single_bit(max_tile_resolution) || min_tile_resolution > max_tile_resolution ||
        max_tile_resolution > resolution)
    {
        throw std::invalid_argument("Invalid shadow atlas allocator configuration");
    }

    // Root node covers the entire atlas
    create_node(0, 0, resolution, invalid_index);
}

uint32_t ShadowAtlasPageAllocator::create_node(uint32_t x, uint32_t y, uint32_t size, uint32_t parent)
{
    Node node{};
    node.x = x;
    node.y = y;
    node.size = size;
    node.parent = parent;

    // Reuse nodes removed by previous quadtree merges
    if (!m_free_nodes.empty())
    {
        const uint32_t index = m_free_nodes.back();
        m_free_nodes.pop_back();

        m_nodes[index] = node;

        return index;
    }

    if (m_nodes.size() >= invalid_index)
        throw std::length_error("Shadow atlas node index limit reached");

    const uint32_t index = static_cast<uint32_t>(m_nodes.size());
    m_nodes.push_back(node);
    return index;
}

void ShadowAtlasPageAllocator::split_node(uint32_t index)
{
    const uint32_t x = m_nodes[index].x;
    const uint32_t y = m_nodes[index].y;
    const uint32_t half = m_nodes[index].size / 2;

    std::array<uint32_t, 4> children{};

    // Top-left, top-right, bottom-left, bottom-right
    children[0] = create_node(x, y, half, index);
    children[1] = create_node(x + half, y, half, index);
    children[2] = create_node(x, y + half, half, index);
    children[3] = create_node(x + half, y + half, half, index);

    m_nodes[index].children = children;
    m_nodes[index].state = NodeState::Split;
}

uint32_t ShadowAtlasPageAllocator::allocate_node(uint32_t index, uint32_t resolution)
{
    const NodeState state = m_nodes[index].state;

    if (m_nodes[index].size < resolution || state == NodeState::Occupied)
    {
        return invalid_index;
    }

    if (state == NodeState::Free)
    {
        if (m_nodes[index].size == resolution)
        {
            m_nodes[index].state = NodeState::Occupied;
            return index;
        }

        split_node(index);
    }

    // A split node searches its children for a fitting block
    for (uint32_t i = 0; i < 4; ++i)
    {
        const uint32_t child = m_nodes[index].children[i];
        const uint32_t allocation = allocate_node(child, resolution);
        if (allocation != invalid_index)
            return allocation;
    }

    return invalid_index;
}

void ShadowAtlasPageAllocator::merge_nodes(uint32_t index)
{
    while (index != invalid_index)
    {
        Node& node = m_nodes[index];
        if (node.state != NodeState::Split)
            return;

        bool all_free = true;
        for (uint32_t child : node.children)
        {
            if (child == invalid_index || m_nodes[child].state != NodeState::Free)
            {
                all_free = false;
                break;
            }
        }

        if (!all_free)
            return;

        // Every child is free, so the parent can become one larger free block
        for (uint32_t& child : node.children)
        {
            m_free_nodes.push_back(child);
            child = invalid_index;
        }

        node.state = NodeState::Free;

        // Try merging the newly freed parent with its siblings
        index = node.parent;
    }
}

bool ShadowAtlasPageAllocator::valid_handle(ShadowAtlasTileHandle handle) const
{
    if (!handle.is_valid() || handle.index >= m_slots.size())
        return false;

    const Slot& slot = m_slots[handle.index];
    return slot.node != invalid_index && slot.generation == handle.generation;
}

std::optional<ShadowAtlasAllocation> ShadowAtlasPageAllocator::allocate(uint32_t resolution)
{
    if (!std::has_single_bit(resolution) || resolution < m_min_tile_resolution || resolution > m_max_tile_resolution)
    {
        return std::nullopt;
    }

    // Node zero is always the root
    const uint32_t node_index = allocate_node(0, resolution);
    if (node_index == invalid_index)
        return std::nullopt;

    uint32_t slot_index = 0;
    if (!m_free_slots.empty())
    {
        slot_index = m_free_slots.back();
        m_free_slots.pop_back();
    }
    else
    {
        if (m_slots.size() >= invalid_index)
            throw std::length_error("Shadow atlas slot index limit reached");

        slot_index = static_cast<uint32_t>(m_slots.size());
        m_slots.emplace_back();
    }

    Slot& slot = m_slots[slot_index];
    slot.node = node_index;

    ++m_allocation_count;
    m_used_area += uint64_t(resolution) * resolution;

    const Node& node = m_nodes[node_index];
    return ShadowAtlasAllocation{ShadowAtlasTileHandle{slot_index, slot.generation},
                                 ShadowAtlasTile{node.x, node.y, node.size}};
}

bool ShadowAtlasPageAllocator::release(ShadowAtlasTileHandle handle)
{
    if (!valid_handle(handle))
        return false;

    Slot& slot = m_slots[handle.index];
    const uint32_t node_index = slot.node;

    const uint32_t size = m_nodes[node_index].size;
    const uint32_t parent = m_nodes[node_index].parent;

    m_nodes[node_index].state = NodeState::Free;
    slot.node = invalid_index;

    // Increment the generation to invalidate old handles
    // Never wrap the generation counter
    if (slot.generation != std::numeric_limits<uint32_t>::max())
    {
        ++slot.generation;
        m_free_slots.push_back(handle.index);
    }

    --m_allocation_count;
    m_used_area -= uint64_t(size) * size;

    merge_nodes(parent);

    return true;
}

std::optional<ShadowAtlasTile> ShadowAtlasPageAllocator::tile(ShadowAtlasTileHandle handle) const
{
    if (!valid_handle(handle))
        return std::nullopt;

    const Node& node = m_nodes[m_slots[handle.index].node];
    return ShadowAtlasTile{node.x, node.y, node.size};
}

uint64_t ShadowAtlasPageAllocator::free_area() const
{
    const uint64_t area = uint64_t(m_resolution) * m_resolution;
    return area - m_used_area;
}

uint32_t ShadowAtlasPageAllocator::largest_free_node(uint32_t index) const
{
    const Node& node = m_nodes[index];
    if (node.state == NodeState::Free)
        return std::min(node.size, m_max_tile_resolution);

    if (node.state == NodeState::Occupied)
        return 0;

    uint32_t largest = 0;
    for (uint32_t child : node.children)
    {
        largest = std::max(largest, largest_free_node(child));
    }

    return largest;
}

uint32_t ShadowAtlasPageAllocator::largest_free_tile() const
{
    return largest_free_node(0);
}

} // namespace omega
