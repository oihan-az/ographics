#include <omega_graphics/assets/assets/mesh/mesh_backend.hpp>
#include <omega_graphics/assets/residency/budget_deferred.hpp>
#include <omega_graphics/assets/core/checked_size.hpp>

#include <algorithm>
#include <stdexcept>
#include <limits>

namespace omega::asset_detail
{

namespace
{

uint64_t aligned(uint64_t value)
{
    return add(value, 3) & ~uint64_t(3);
}

uint32_t page_capacity(uint32_t required, uint64_t unit_bytes, uint64_t target_bytes, uint64_t max_units)
{
    if (required > max_units)
        throw std::overflow_error("Mesh exceeds page addressing limits");

    return static_cast<uint32_t>(std::clamp<uint64_t>(target_bytes / unit_bytes, required, max_units));
}

constexpr ogfx::MemoryBarrierInfo mesh_barrier{
    ogfx::PipelineStage::Transfer, ogfx::PipelineStage::AllCommands, ogfx::AccessFlags::TransferWrite,
    ogfx::AccessFlags::VertexAttributeRead | ogfx::AccessFlags::IndexRead | ogfx::AccessFlags::ShaderRead};

} // namespace

std::shared_ptr<MeshAllocation> MeshBackend::allocate(const MeshMetadata& meta, const VertexPageLayout& layout,
                                                      uint64_t budget, uint64_t target_bytes)
{
    auto allocation = std::make_shared<MeshAllocation>();
    auto& vertices = allocation->vertices;
    auto& indices = allocation->indices;

    VertexPoolEntry* entry = nullptr;
    for (auto& candidate : m_vertex_pages)
    {
        if (candidate.page->layout == layout && vertices.try_allocate(candidate.page, meta.vertex_count))
        {
            entry = &candidate;
            break;
        }
    }

    std::shared_ptr<IndexPage> selected;
    if (meta.index_count)
    {
        const auto preferred = entry ? entry->preferred_indices.lock() : nullptr;
        if (preferred && indices.try_allocate(preferred, meta.index_count))
            selected = preferred;
        else
        {
            for (const auto& page : m_index_pages)
                if (page != preferred && indices.try_allocate(page, meta.index_count))
                {
                    selected = page;
                    break;
                }
        }
    }

    // Keep new pages local until both ranges are secured
    std::shared_ptr<VertexPage> new_vertices;
    const bool need_indices = meta.index_count && !indices.page();
    const uint64_t index_min = need_indices ? IndexPage::byte_offset(meta.index_count) : 0;
    if (index_min > budget)
        throw BudgetDeferred("Index page exceeds budget");

    const uint32_t new_pages = uint32_t(!entry) + uint32_t(need_indices);
    if (new_pages)
        target_bytes = std::min(target_bytes, budget / new_pages);

    if (!entry)
    {
        const uint64_t max_units = uint64_t((std::numeric_limits<int32_t>::max)()) / layout.granularity() + 1;
        const auto units = page_capacity(layout.allocation_count(meta.vertex_count), layout.unit_size(),
                                         std::min(target_bytes, budget - index_min), max_units);
        new_vertices = std::make_shared<VertexPage>(m_physical, m_device, layout, units, budget - index_min);
        if (!vertices.try_allocate(new_vertices, meta.vertex_count))
            throw std::logic_error("Fresh vertex page cannot fit mesh");

        budget -= new_vertices->buffer().allocation_size();
    }

    if (need_indices)
    {
        const auto capacity = page_capacity(meta.index_count, sizeof(uint32_t), std::min(target_bytes, budget),
                                            (std::numeric_limits<uint32_t>::max)());
        selected = std::make_shared<IndexPage>(m_physical, m_device, capacity, budget);
        if (!indices.try_allocate(selected, meta.index_count))
            throw std::logic_error("Fresh index page cannot fit mesh");
    }

    if (new_vertices)
    {
        m_vertex_pages.push_back({new_vertices, {}});
        entry = &m_vertex_pages.back();
    }
    if (need_indices)
        m_index_pages.push_back(selected);
    if (selected)
        entry->preferred_indices = selected;

    return allocation;
}

MeshUploadState MeshBackend::begin_upload(const MeshMetadata& meta, uint64_t version, uint64_t budget)
{
    const VertexPageLayout layout(meta.vertex_input);
    const auto& bindings = meta.vertex_input.bindings;
    if (!meta.vertex_count || meta.vertex_stream_bytes.size() != bindings.size())
        throw std::invalid_argument("Invalid mesh streams");

    for (size_t i = 0; i < bindings.size(); ++i)
    {
        if (meta.vertex_stream_bytes[i] != mul(meta.vertex_count, bindings[i].stride))
            throw std::invalid_argument("Invalid mesh stream size");
    }

    auto result = std::make_shared<GpuMeshRepresentation>();
    result->version = version;
    result->bytes =
        add(layout.page_size(layout.allocation_count(meta.vertex_count)), IndexPage::byte_offset(meta.index_count));
    auto& draw = result->draw;
    std::vector<uint64_t> vertex_offsets;
    vertex_offsets.reserve(bindings.size());
    try
    {
        result->allocation = allocate(meta, layout, budget, m_page_size);
    }
    catch (const BudgetDeferred&)
    {
        if (!budget || !m_page_size)
            throw;

        // Retry with only the required units, including device allocation padding
        result->allocation = allocate(meta, layout, budget, 0);
    }

    const auto& vertices = result->allocation->vertices;
    const auto& page = *vertices.page();
    draw.vertex_bindings = page.bindings();
    draw.geometry.first_vertex = vertices.first();
    for (const auto& binding : bindings)
        vertex_offsets.push_back(vertex_upload_offset(draw, binding));

    draw.geometry.vertex_count = meta.vertex_count;
    draw.geometry.index_count = meta.index_count;
    if (meta.index_count)
    {
        const auto& indices = result->allocation->indices;
        draw.index_buffer = &indices.page()->buffer();
        draw.geometry.first_index = indices.first();
    }

    return {std::move(result), std::move(vertex_offsets), {}};
}

UploadChunk MeshBackend::plan_chunk(const MeshMetadata& meta, UploadCursor cursor, uint64_t byte_budget)
{
    if (cursor.finished)
        return {};

    const uint64_t capacity = byte_budget & ~uint64_t(3);
    if (!capacity)
        return {};

    const auto begin = cursor;

    while (cursor.region < meta.region_count() && cursor.offset == meta.region_size(cursor.region))
    {
        ++cursor.region;
        cursor.offset = 0;
    }

    if (cursor.region == meta.region_count())
        return {};

    const uint64_t region_bytes = meta.region_size(cursor.region);

    if (cursor.offset > region_bytes || cursor.offset % 4)
    {
        throw std::logic_error("Invalid mesh upload cursor");
    }

    const uint64_t count = std::min(capacity, region_bytes - cursor.offset);

    UploadChunk chunk;
    chunk.begin = begin;
    chunk.source_region = cursor.region;
    chunk.source_offset = cursor.offset;
    chunk.source_bytes = count;
    chunk.transfer_bytes = aligned(count);

    cursor.offset += count;
    while (cursor.region < meta.region_count() && cursor.offset == meta.region_size(cursor.region))
    {
        ++cursor.region;
        cursor.offset = 0;
    }

    cursor.finished = cursor.region == meta.region_count();

    chunk.next = cursor;

    return chunk;
}

void MeshBackend::record_chunk(const MeshUploadState& state, const UploadChunk& chunk, std::span<const std::byte> bytes,
                               GpuUploadManager::Batch& batch)
{
    if (bytes.size() != chunk.source_bytes)
    {
        throw std::invalid_argument("Incorrect mesh chunk size");
    }

    const auto& destination = state.destination;

    batch.usage.protect(destination);

    const auto& allocation = *destination->allocation;
    const auto& draw = destination->draw;
    const auto region = chunk.source_region;

    if (region < state.vertex_offsets.size())
    {
        const auto offset = state.vertex_offsets[region];
        batch.copy_buffer(bytes, allocation.vertices.page()->buffer(), add(offset, chunk.source_offset), mesh_barrier);
    }
    else if (region == state.vertex_offsets.size() && allocation.indices.page())
    {
        const auto offset = IndexPage::byte_offset(draw.geometry.first_index);
        batch.copy_buffer(bytes, allocation.indices.page()->buffer(), add(offset, chunk.source_offset), mesh_barrier);
    }
    else
        throw std::logic_error("Invalid mesh upload region");
}

uint64_t MeshBackend::committed_bytes() const
{
    uint64_t result = 0;
    for (const auto& entry : m_vertex_pages)
        result = add(result, entry.page->buffer().allocation_size());
    for (const auto& page : m_index_pages)
        result = add(result, page->buffer().allocation_size());
    return result;
}

void MeshBackend::trim()
{
    std::erase_if(m_vertex_pages, [](const auto& entry) { return entry.page.use_count() == 1; });
    std::erase_if(m_index_pages, [](const auto& page) { return page.use_count() == 1; });
}

} // namespace omega::asset_detail
