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
std::shared_ptr<GpuMeshRepresentation> MeshBackend::upload(const MeshAsset& asset, uint64_t version, GpuUploadManager::Batch& batch, uint64_t budget)
{
    uint64_t bytes = aligned(asset.indices.size() * sizeof(uint32_t));
    for (const auto& stream : asset.vertex_data) 
        bytes += aligned(stream.size());

    auto range = allocate(bytes, budget);
    auto result = std::make_shared<GpuMeshRepresentation>();
    result->allocation = range;
    result->bytes = bytes;
    result->version = version;

    // Protect before recording any commands that refer to this allocation
    batch.usage.protect(result);
    auto& buffer = *range->page->buffer;
    uint64_t offset = range->offset;
    for (size_t i = 0; i < asset.vertex_data.size(); ++i)
    {
        const auto& stream = asset.vertex_data[i];
        batch.copy_buffer(stream, buffer, offset, mesh_barrier);
        result->draw.vertex_bindings.push_back({&buffer, asset.vertex_input.bindings[i].binding, offset});
        offset += aligned(stream.size());
    }

    result->draw.vertex_count = asset.vertex_count;
    result->draw.index_count = static_cast<uint32_t>(asset.indices.size());
    if (!asset.indices.empty())
    {
        batch.copy_buffer(std::as_bytes(std::span(asset.indices)), buffer, offset, mesh_barrier);
        result->draw.index_buffer = &buffer;
        result->draw.index_offset = offset;
    }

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
