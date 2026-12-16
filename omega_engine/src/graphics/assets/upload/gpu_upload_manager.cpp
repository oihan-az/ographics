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
                                   GpuSubmissionTracker& tracker, uint32_t contexts, uint64_t page_size,
                                   uint64_t staging_limit)
    : m_physical(physical), m_device(device), m_tracker(tracker), m_page_size(page_size), m_limit(staging_limit)
{
    if (!contexts || !page_size || page_size > staging_limit)
        throw std::invalid_argument("Invalid upload configuration");

    m_slots.resize(contexts);
    for (auto& slot : m_slots)
        slot.pool = std::make_unique<ogfx::CommandPool>(device, device.queue(ogfx::QueueType::Graphics),
                                                        ogfx::CommandPoolDesc{true, true});
}

GpuUploadManager::~GpuUploadManager()
{
    drain();
}

GpuUploadManager::Batch* GpuUploadManager::begin()
{
    if (m_active)
        throw std::logic_error("Upload batch already open");

    m_tracker.poll();

    for (auto& slot : m_slots)
    {
        if (!slot.token.complete())
            continue;

        // Release dedicated oversized staging pages
        // Ordinary pages remain available for reuse
        std::erase_if(slot.pages, [this](const Page& page) { return page.buffer->size() > m_page_size; });

        for (auto& page : slot.pages)
        {
            page.cursor = 0;
            page.committed_cursor = 0;
        }

        slot.recorded = 0;

        slot.usage = std::make_shared<AssetUsageContext>();

        m_active = &slot;

        try
        {
            return begin_item();
        }
        catch (...)
        {
            cancel();

            throw;
        }
    }

    return nullptr;
}

GpuUploadManager::Batch* GpuUploadManager::begin_item()
{
    if (!m_active || m_batch)
        throw std::logic_error("Invalid upload item state");

    auto& slot = *m_active;
    if (slot.recorded == slot.commands.size())
    {
        slot.commands.push_back(std::make_unique<ogfx::CommandBuffer>(*slot.pool));
    }

    auto& cmd = *slot.commands[slot.recorded];

    m_item_usage = std::make_shared<AssetUsageContext>();

    m_batch.reset(new Batch(*this, cmd, *m_item_usage));

    cmd.reset();

    cmd.begin();

    return m_batch.get();
}

void GpuUploadManager::commit_item()
{
    if (!m_active || !m_batch)
        throw std::logic_error("No open upload item");

    m_batch->commands.end();

    // The complete batch now owns this item's protected allocations
    m_active->usage->protect(m_item_usage);

    ++m_active->recorded;

    // Staging allocations made by this item are committed
    for (auto& page : m_active->pages)
        page.committed_cursor = page.cursor;

    m_batch.reset();

    m_item_usage.reset();
}

void GpuUploadManager::discard_item()
{
    if (!m_active || !m_batch)
        return;

    // Reset commands before releasing any resources
    // referenced by the unsuccessful recording
    m_batch->commands.reset();

    m_batch.reset();

    m_item_usage.reset();

    // Restore staging allocation cursors to their last
    // successfully committed positions
    for (auto& page : m_active->pages)
        page.cursor = page.committed_cursor;

    // Pages that contain no committed data can be reclaimed
    std::erase_if(m_active->pages, [](const Page& page) { return page.cursor == 0; });
}

GpuSubmissionTracker::Token GpuUploadManager::submit()
{
    if (!m_active)
        throw std::logic_error("No open upload batch");

    // Also supports the existing single-recording use case
    if (m_batch)
        commit_item();

    auto& slot = *m_active;

    if (!slot.recorded)
        throw std::logic_error("Empty upload batch");

    ogfx::SubmitDesc desc;
    desc.command_buffers.reserve(slot.recorded);
    for (size_t i = 0; i < slot.recorded; ++i)
    {
        desc.command_buffers.push_back(slot.commands[i].get());
    }

    // Keep every committed recording's allocations alive
    // until the shared submission completes
    AssetUsageContext usage;
    usage.protect(slot.usage);

    slot.token = m_tracker.submit(m_device.queue(ogfx::QueueType::Graphics), std::move(desc), std::move(usage));
    slot.usage.reset();

    m_active = nullptr;

    return slot.token;
}

void GpuUploadManager::cancel()
{
    if (!m_active)
        return;

    discard_item();

    auto& slot = *m_active;

    // Reset all committed recordings before releasing
    // their destination allocations
    for (size_t i = 0; i < slot.recorded; ++i)
        slot.commands[i]->reset();

    slot.recorded = 0;

    slot.usage.reset();

    for (auto& page : slot.pages)
    {
        page.cursor = 0;
        page.committed_cursor = 0;
    }

    m_item_usage.reset();

    m_active = nullptr;
}

void GpuUploadManager::drain()
{
    cancel();
    for (auto& slot : m_slots)
        m_tracker.wait(slot.token);
}

uint64_t GpuUploadManager::committed_bytes() const
{
    uint64_t bytes = 0;
    for (const auto& slot : m_slots)
        for (const auto& page : slot.pages)
            bytes += page.buffer->allocation_size();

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

GpuUploadManager::StagingSlice GpuUploadManager::stage(std::span<const std::byte> bytes, uint64_t alignment,
                                                       uint64_t padded_size)
{
    if (!m_active || !m_batch || bytes.empty() || padded_size < bytes.size())
    {
        throw std::invalid_argument("Invalid staging request");
    }

    const auto write = [&](Page& page, uint64_t offset)
    {
        std::memcpy(page.mapped + offset, bytes.data(), bytes.size());

        std::memset(page.mapped + offset + bytes.size(), 0, static_cast<size_t>(padded_size - bytes.size()));

        page.cursor = offset + padded_size;

        return StagingSlice{page.buffer.get(), offset, padded_size};
    };

    // Prefer existing staging pages
    for (auto& page : m_active->pages)
    {
        const auto offset = align_up(page.cursor, alignment);
        if (offset <= page.buffer->size() && padded_size <= page.buffer->size() - offset)
        {
            return write(page, offset);
        }
    }

    const uint64_t capacity = std::max(m_page_size, padded_size);

    const auto make_room = [&](uint64_t required)
    {
        if (required > m_limit)
        {
            throw std::runtime_error("Single staging allocation exceeds limit");
        }

        // Reclaim staging pages that are not being used
        // before reporting memory pressure
        if (committed_bytes() > m_limit - required)
        {
            trim_idle_pages();
            std::erase_if(m_active->pages, [](const Page& page) { return page.cursor == 0; });
        }

        uint64_t active_bytes = 0;

        for (const auto& page : m_active->pages)
            active_bytes += page.buffer->allocation_size();

        if (active_bytes > m_limit - required)
        {
            if (m_active->recorded != 0)
            {
                throw StagingBudgetDeferred("Upload batch staging capacity exhausted");
            }

            throw std::runtime_error("Asset upload exceeds staging capacity");
        }

        if (committed_bytes() > m_limit - required)
        {
            throw StagingBudgetDeferred("Staging budget exhausted");
        }
    };

    make_room(capacity);

    Page page;
    page.buffer = std::make_unique<ogfx::Buffer>(
        m_physical, m_device,
        ogfx::BufferDesc{capacity, ogfx::BufferUsage::TransferSrc,
                         ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent});

    page.buffer->allocate_memory();
    page.buffer->bind_memory();

    // The actual allocation may be larger than the
    // requested buffer capacity
    make_room(page.buffer->allocation_size());

    page.mapped = static_cast<std::byte*>(page.buffer->map_coherent());

    m_active->pages.push_back(std::move(page));

    return write(m_active->pages.back(), 0);
}

GpuUploadManager::StagingSlice GpuUploadManager::Batch::stage(std::span<const std::byte> bytes, uint64_t alignment)
{
    return m_owner.stage(bytes, alignment, bytes.size());
}

void GpuUploadManager::Batch::copy_buffer(std::span<const std::byte> bytes, ogfx::Buffer& destination, uint64_t offset,
                                          const ogfx::MemoryBarrierInfo& barrier)
{
    const auto size = align_up(bytes.size(), 4);
    if (offset % 4 || offset > destination.size() || size > destination.size() - offset)
        throw std::invalid_argument("Invalid GPU buffer copy range");

    auto source = m_owner.stage(bytes, 4, size);
    commands.copy_buffer_to_buffer({source.buffer, &destination, source.offset, offset, size});
    commands.buffer_barrier({&destination, offset, size, barrier});
}
} // namespace omega
