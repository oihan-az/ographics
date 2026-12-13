#include <omega/graphics/assets/upload/gpu_upload_manager.hpp>

#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace omega
{

namespace
{

uint64_t align_up(uint64_t value, uint64_t alignment)
{
    if (!alignment || value > std::numeric_limits<uint64_t>::max() - (alignment - 1))
        throw std::overflow_error("Invalid staging alignment");

    return ((value + alignment - 1) / alignment) * alignment;
}

} // namespace

GpuUploadManager::GpuUploadManager(const ogfx::PhysicalDevice& physical, ogfx::Device& device,
    GpuSubmissionTracker& tracker, uint32_t contexts, uint64_t page_size, uint64_t staging_limit)
    : m_physical(physical), m_device(device), m_tracker(tracker), m_page_size(page_size), m_limit(staging_limit)
{
    if (!contexts || !page_size || page_size > staging_limit)
        throw std::invalid_argument("Invalid upload configuration");

    m_slots.resize(contexts);
    for (auto& slot : m_slots)
    {
        slot.pool = std::make_unique<ogfx::CommandPool>(device, device.queue(ogfx::QueueType::Graphics), ogfx::CommandPoolDesc{true, true});
        slot.commands = std::make_unique<ogfx::CommandBuffer>(*slot.pool);
    }
}

GpuUploadManager::~GpuUploadManager() { drain(); }

GpuUploadManager::Batch* GpuUploadManager::begin()
{
    if (m_active) 
        throw std::logic_error("Upload batch already open");

    m_tracker.poll();
    for (auto& slot : m_slots)
    {
        if (!slot.token.complete()) 
            continue;

        slot.commands->reset();

        // Keep ordinary pages
        // Release dedicated oversized staging allocations
        std::erase_if(slot.pages, [this](const Page& p) { return p.buffer->size() > m_page_size; });

        for (auto& page : slot.pages) 
            page.cursor = 0;

        slot.commands->begin();
        m_active = &slot;
        m_batch.reset(new Batch(*this, *slot.commands, slot.usage));
        return m_batch.get();
    }

    return nullptr;
}

GpuSubmissionTracker::Token GpuUploadManager::submit()
{
    if (!m_active) 
        throw std::logic_error("No open upload batch");

    auto* slot = m_active;
    slot->commands->end();

    ogfx::SubmitDesc desc;
    desc.command_buffers.push_back(slot->commands.get());

    slot->token = m_tracker.submit(m_device.queue(ogfx::QueueType::Graphics), std::move(desc), std::move(slot->usage));

    m_batch.reset();
    m_active = nullptr;
    return slot->token;
}

void GpuUploadManager::cancel()
{
    if (!m_active) 
        return;

    m_active->commands->reset();
    m_active->usage = AssetUsageContext{};
    m_active->pages.clear();
    m_batch.reset();
    m_active = nullptr;
}

void GpuUploadManager::drain()
{
    cancel();
    for (auto& slot : m_slots) m_tracker.wait(slot.token);
}

uint64_t GpuUploadManager::committed_bytes() const
{
    uint64_t bytes = 0;
    for (const auto& slot : m_slots)
        for (const auto& page : slot.pages) bytes += page.buffer->allocation_size();

    return bytes;
}

void GpuUploadManager::trim_idle_pages()
{
    for (auto& slot : m_slots)
    {
        if (&slot != m_active && slot.token.complete())
            slot.pages.clear();
    }
}

GpuUploadManager::StagingSlice GpuUploadManager::stage(std::span<const std::byte> bytes, uint64_t alignment, uint64_t padded_size)
{
    if (!m_active || bytes.empty() || padded_size < bytes.size())
        throw std::invalid_argument("Invalid staging request");

    auto write = [&](Page& page, uint64_t offset)
    {
        std::memcpy(page.mapped + offset, bytes.data(), bytes.size());
        std::memset(page.mapped + offset + bytes.size(), 0, static_cast<size_t>(padded_size - bytes.size()));
        page.cursor = offset + padded_size;
        return StagingSlice{page.buffer.get(), offset, padded_size};
    };

    for (auto& page : m_active->pages)
    {
        const auto offset = align_up(page.cursor, alignment);
        if (offset <= page.buffer->size() && padded_size <= page.buffer->size() - offset)
            return write(page, offset);
    }

    const uint64_t capacity = std::max(m_page_size, padded_size);
    if (capacity > m_limit) 
        throw std::runtime_error("Single upload exceeds staging capacity");

    uint64_t active_bytes = 0;
    for (const auto& page : m_active->pages) 
        active_bytes += page.buffer->allocation_size();

    if (active_bytes > m_limit - capacity)
        throw std::runtime_error("Asset upload exceeds staging capacity");

    if (committed_bytes() > m_limit - capacity) 
        trim_idle_pages();

    if (capacity > m_limit || committed_bytes() > m_limit - capacity)
        throw StagingBudgetDeferred("Staging budget exhausted");

    Page page;
    page.buffer = std::make_unique<ogfx::Buffer>(m_physical, m_device, 
    ogfx::BufferDesc
    {
        capacity, ogfx::BufferUsage::TransferSrc,
        ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent
    });

    page.buffer->allocate_memory();
    page.buffer->bind_memory();
    if (page.buffer->allocation_size() > m_limit - active_bytes)
        throw std::runtime_error("Asset upload exceeds staging allocation limit");

    if (page.buffer->allocation_size() > m_limit - committed_bytes())
        throw StagingBudgetDeferred("Staging allocation exceeds budget");

    page.mapped = static_cast<std::byte*>(page.buffer->map_coherent());
    m_active->pages.push_back(std::move(page));

    return write(m_active->pages.back(), 0);
}

GpuUploadManager::StagingSlice GpuUploadManager::Batch::stage(std::span<const std::byte> bytes, uint64_t alignment)
{
    return m_owner.stage(bytes, alignment, bytes.size());
}

void GpuUploadManager::Batch::copy_buffer(std::span<const std::byte> bytes, ogfx::Buffer& destination, uint64_t offset, const ogfx::MemoryBarrierInfo& barrier)
{
    const auto size = align_up(bytes.size(), 4);
    if (offset % 4 || offset > destination.size() || size > destination.size() - offset)
        throw std::invalid_argument("Invalid GPU buffer copy range");

    auto source = m_owner.stage(bytes, 4, size);
    commands.copy_buffer_to_buffer({source.buffer, &destination, source.offset, offset, size});
    commands.buffer_barrier({&destination, offset, size, barrier});
}
} // namespace omega
