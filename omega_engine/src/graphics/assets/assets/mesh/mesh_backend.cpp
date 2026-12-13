#include <omega/graphics/assets/assets/mesh/mesh_backend.hpp>
#include <omega/graphics/assets/residency/budget_deferred.hpp>

#include <algorithm>
#include <stdexcept>

namespace omega::asset_detail
{

namespace
{
uint64_t aligned(uint64_t n) { return (n + 3) & ~uint64_t(3); }
constexpr ogfx::MemoryBarrierInfo mesh_barrier{
    ogfx::PipelineStage::Transfer, ogfx::PipelineStage::AllCommands,
    ogfx::AccessFlags::TransferWrite, ogfx::AccessFlags::VertexAttributeRead |
    ogfx::AccessFlags::IndexRead | ogfx::AccessFlags::ShaderRead};
} // namespace

std::shared_ptr<MeshBackend::Range> MeshBackend::allocate(uint64_t size, uint64_t budget)
{
    for (auto& page : m_pages)
    {
        std::erase_if(page->ranges, [](const auto& range){ return range.expired(); });
        std::vector<std::shared_ptr<Range>> live;
        for (auto& weak : page->ranges) 
            if (auto range = weak.lock()) 
                live.push_back(std::move(range));

        std::sort(live.begin(), live.end(), [](const auto& a, const auto& b){ return a->offset < b->offset; });
        uint64_t offset = 0;
        for (const auto& range : live)
        {
            if (size <= range->offset - offset) break;
            offset = range->offset + range->size;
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
    page->buffer = std::make_unique<ogfx::Buffer>(m_physical, m_device, 
    ogfx::BufferDesc
    {
        capacity, 
        ogfx::BufferUsage::Vertex | ogfx::BufferUsage::Index |
        ogfx::BufferUsage::Storage | ogfx::BufferUsage::TransferDst, 
        ogfx::MemoryProperty::DeviceLocal}
    );

    page->buffer->allocate_memory();
    page->buffer->bind_memory();

    if (page->buffer->allocation_size() > budget) 
        throw BudgetDeferred("Mesh allocation exceeds budget");

    auto range = std::make_shared<Range>(Range{page, 0, size});
    page->ranges.push_back(range);
    m_pages.push_back(std::move(page));

    return range;
}
MeshUploadState MeshBackend::begin_upload(const MeshAsset& asset, uint64_t version, uint64_t budget)
{
    uint64_t bytes = aligned(asset.indices.size() * sizeof(uint32_t));
    for (const auto& stream : asset.vertex_data)
        bytes += aligned(stream.size());

    auto range = allocate(bytes, budget);

    auto result = std::make_shared<GpuMeshRepresentation>();
    result->allocation = range;
    result->bytes = bytes;
    result->version = version;

    auto& buffer = *range->page->buffer;
    uint64_t offset = range->offset;

    result->draw.vertex_bindings.reserve(asset.vertex_data.size());

    for (size_t i = 0; i < asset.vertex_data.size(); ++i)
    {
        result->draw.vertex_bindings.push_back({&buffer, asset.vertex_input.bindings[i].binding, offset});
        offset += aligned(asset.vertex_data[i].size());
    }

    result->draw.vertex_count = asset.vertex_count;
    result->draw.index_count = static_cast<uint32_t>(asset.indices.size());

    if (!asset.indices.empty())
    {
        result->draw.index_buffer = &buffer;
        result->draw.index_offset = offset;
    }

    return {std::move(result), {}};
}

UploadStep MeshBackend::upload_chunk(const MeshAsset& asset, const MeshUploadState& state, UploadCursor cursor,
                                     GpuUploadManager::Batch& batch, uint64_t byte_budget)
{
    UploadStep result{cursor, 0};

    const auto& destination = state.destination;

    batch.usage.protect(destination);

    const auto range = std::static_pointer_cast<const Range>(destination->allocation);
    auto& buffer = *range->page->buffer;

    const size_t vertex_streams = asset.vertex_data.size();
    const size_t region_count = vertex_streams + (!asset.indices.empty() ? 1 : 0);
    while (result.next.region < region_count)
    {
        std::span<const std::byte> source;

        uint64_t destination_offset = 0;

        const auto region = result.next.region;
        if (region < vertex_streams)
        {
            source = std::span<const std::byte>(asset.vertex_data[region]);

            destination_offset = destination->draw.vertex_bindings[region].offset;
        }
        else
        {
            source = std::as_bytes(std::span(asset.indices));

            destination_offset = destination->draw.index_offset;
        }

        const uint64_t offset = result.next.offset;

        if (offset >= source.size())
        {
            ++result.next.region;

            result.next.offset = 0;

            continue;
        }

        const uint64_t remaining = byte_budget - result.bytes;

        // Buffer copies require four-byte alignment
        const uint64_t capacity = remaining & ~uint64_t(3);
        if (!capacity)
            break;

        const uint64_t source_remaining = source.size() - offset;
        const uint64_t count = std::min(source_remaining, capacity);
        batch.copy_buffer(source.subspan(static_cast<size_t>(offset), static_cast<size_t>(count)), buffer, destination_offset + offset, mesh_barrier);

        result.bytes += aligned(count);
        result.next.offset += count;
        if (result.next.offset == source.size())
        {
            ++result.next.region;
            result.next.offset = 0;
        }
    }

    result.next.finished = result.next.region == region_count;

    return result;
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
    std::erase_if(m_pages, [](const auto& page){ return page.use_count() == 1; });
}

} // namespace omega::asset_detail
