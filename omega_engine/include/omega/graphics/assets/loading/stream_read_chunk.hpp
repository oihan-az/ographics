#ifndef OMEGA_GRAPHICS_ASSET_STREAM_READ_CHUNK_HPP
#define OMEGA_GRAPHICS_ASSET_STREAM_READ_CHUNK_HPP

#include <omega/graphics/assets/upload/upload_progress.hpp>

#include <atomic>
#include <exception>
#include <memory>
#include <vector>

namespace omega::asset_detail
{

class StreamReadChunk
{
  public:
    using Counter = std::atomic<uint64_t>;

    StreamReadChunk(UploadChunk plan, std::shared_ptr<Counter> reserved_bytes)
        : plan(plan), m_reserved_bytes(std::move(reserved_bytes))
    {
        m_reserved_bytes->fetch_add(plan.source_bytes, std::memory_order_relaxed);
    }

    ~StreamReadChunk()
    {
        // Release the actual allocation before making
        // its memory reservation available again
        std::vector<std::byte>().swap(data);

        m_reserved_bytes->fetch_sub(plan.source_bytes, std::memory_order_relaxed);
    }

    StreamReadChunk(const StreamReadChunk&) = delete;

    StreamReadChunk& operator=(const StreamReadChunk&) = delete;

    bool ready() const
    {
        return completed.load(std::memory_order_acquire);
    }

    const UploadChunk plan;

    std::vector<std::byte> data;

    std::exception_ptr error;

    std::atomic<bool> completed{false};

    std::atomic<bool> cancelled{false};

  private:
    std::shared_ptr<Counter> m_reserved_bytes;
};

} // namespace omega::asset_detail

#endif OMEGA_GRAPHICS_ASSET_STREAM_READ_CHUNK_HPP
