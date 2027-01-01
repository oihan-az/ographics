#include <omega_graphics/assets/assets/mesh/mesh_backend.hpp>
#include <omega_graphics/assets/residency/budget_deferred.hpp>
#include <omega_graphics/assets/core/checked_size.hpp>

#include <algorithm>
#include <stdexcept>
#include <numeric>

namespace omega::asset_detail
{

namespace
{
uint64_t aligned(uint64_t value, uint64_t alignment = 4)
{
    const uint64_t remainder = value % alignment;
    return remainder == 0 ? value : add(value, alignment - remainder);
}

uint64_t mesh_alignment(const MeshMetadata& meta)
{
    const auto& bindings = meta.vertex_input.bindings;

    // Multiple vertex streams require independent binding offsets
    if (bindings.size() != 1)
        return 4;

    const auto& binding = bindings.front();
    if (binding.input_rate != ogfx::VertexInputRate::Vertex || binding.stride == 0)
        throw std::invalid_argument("Invalid mesh vertex binding");

    return std::lcm<uint64_t>(4, binding.stride);
}

constexpr ogfx::MemoryBarrierInfo mesh_barrier{
    ogfx::PipelineStage::Transfer, ogfx::PipelineStage::AllCommands, ogfx::AccessFlags::TransferWrite,
    ogfx::AccessFlags::VertexAttributeRead | ogfx::AccessFlags::IndexRead | ogfx::AccessFlags::ShaderRead};

} // namespace

std::shared_ptr<MeshBackend::Range> MeshBackend::allocate(uint64_t size, uint64_t alignment, uint64_t budget)
{
    for (auto& page : m_pages)
    {
        std::erase_if(page->ranges, [](const auto& range) { return range.expired(); });

        std::vector<std::shared_ptr<Range>> live;

        for (auto& weak : page->ranges)
            if (auto range = weak.lock())
                live.push_back(std::move(range));

        std::sort(live.begin(), live.end(), [](const auto& a, const auto& b) { return a->offset < b->offset; });

        uint64_t offset = 0;

        for (const auto& range : live)
        {
            if (offset <= range->offset && size <= range->offset - offset)
                break;

            offset = aligned(add(range->offset, range->size), alignment);
        }

        if (offset <= page->buffer->size() && size <= page->buffer->size() - offset)
        {
            auto range = std::make_shared<Range>(Range{page, offset, size});

            page->ranges.push_back(range);

            return range;
        }
    }

    const uint64_t capacity = std::min(std::max(m_page_size, size), budget);

    if (size > budget)
        throw BudgetDeferred("Mesh page budget exhausted");

    auto page = std::make_shared<Page>();

    page->buffer =
        std::make_unique<ogfx::Buffer>(m_physical, m_device,
                                       ogfx::BufferDesc{capacity,
                                                        ogfx::BufferUsage::Vertex | ogfx::BufferUsage::Index |
                                                            ogfx::BufferUsage::Storage | ogfx::BufferUsage::TransferDst,
                                                        ogfx::MemoryProperty::DeviceLocal});

    page->buffer->allocate_memory();
    page->buffer->bind_memory();

    if (page->buffer->allocation_size() > budget)
        throw BudgetDeferred("Mesh allocation exceeds budget");

    auto range = std::make_shared<Range>(Range{page, 0, size});

    page->ranges.push_back(range);
    m_pages.push_back(std::move(page));

    return range;
}

MeshUploadState MeshBackend::begin_upload(const MeshMetadata& meta, uint64_t version, uint64_t budget)
{
    uint64_t bytes = aligned(uint64_t(meta.index_count) * sizeof(uint32_t));

    for (const auto stream_bytes : meta.vertex_stream_bytes)
    {
        bytes = add(bytes, aligned(stream_bytes));
    }

    const uint64_t alignment = mesh_alignment(meta);
    auto range = allocate(bytes, alignment, budget);

    auto result = std::make_shared<GpuMeshRepresentation>();
    result->allocation = range;
    result->bytes = bytes;
    result->version = version;

    auto& buffer = *range->page->buffer;
    uint64_t offset = range->offset;

    result->draw.vertex_bindings.reserve(meta.vertex_stream_bytes.size());

    for (size_t i = 0; i < meta.vertex_stream_bytes.size(); ++i)
    {
        result->draw.vertex_bindings.push_back({&buffer, meta.vertex_input.bindings.at(i).binding, offset});

        offset += aligned(meta.vertex_stream_bytes[i]);
    }

    result->draw.vertex_count = meta.vertex_count;
    result->draw.index_count = meta.index_count;

    if (meta.index_count)
    {
        result->draw.index_buffer = &buffer;
        result->draw.index_offset = offset;
    }

    return {std::move(result), {}};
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

    const auto range = std::static_pointer_cast<const Range>(destination->allocation);
    auto& buffer = *range->page->buffer;

    uint64_t offset = 0;

    if (chunk.source_region < destination->draw.vertex_bindings.size())
    {
        offset = destination->draw.vertex_bindings[chunk.source_region].offset;
    }
    else
    {
        if (!destination->draw.index_buffer)
        {
            throw std::logic_error("Missing mesh index allocation");
        }

        offset = destination->draw.index_offset;
    }

    batch.copy_buffer(bytes, buffer, offset + chunk.source_offset, mesh_barrier);
}

uint64_t MeshBackend::committed_bytes() const
{
    uint64_t result = 0;
    for (const auto& page : m_pages)
        result += page->buffer->allocation_size();

    return result;
}

void MeshBackend::trim()
{
    std::erase_if(m_pages, [](const auto& page) { return page.use_count() == 1; });
}

} // namespace omega::asset_detail
