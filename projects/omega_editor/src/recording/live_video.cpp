#include <omega_editor/recording/live_video.hpp>

#include <exception>
#include <utility>

namespace omega_editor
{

LiveVideo::LiveVideo(const std::filesystem::path& executable, const std::filesystem::path& destination,
                     VideoExtent source, VideoExtent target, int fps, VideoPixelFormat format, VideoExtent display)
    : m_worker([this, executable, destination, source, target, fps, format, display](std::stop_token stop)
               { encode(stop, executable, destination, source, target, fps, format, display); })
{
}

void LiveVideo::submit(unsigned slot, std::span<const unsigned char> pixels)
{
    Frame frame{slot, {pixels.begin(), pixels.end()}};
    {
        const std::scoped_lock lock(m_mutex);
        // Keep only the newest pending frame when encoding falls behind
        m_pending = std::move(frame);
    }
    m_work.notify_one();
}

void LiveVideo::finish(unsigned frame_count)
{
    {
        const std::scoped_lock lock(m_mutex);
        m_frame_count = frame_count;
    }
    m_work.notify_one();
}

void LiveVideo::cancel()
{
    m_worker.request_stop();
}

std::optional<std::string> LiveVideo::result() const
{
    const std::scoped_lock lock(m_mutex);
    return m_result;
}

void LiveVideo::encode(std::stop_token stop, const std::filesystem::path& executable,
                       const std::filesystem::path& destination, VideoExtent source, VideoExtent target, int fps,
                       VideoPixelFormat format, VideoExtent display)
{
    std::string error;
    try
    {
        VideoEncoder encoder(executable, destination, source, target, fps, format, display);
        std::vector<unsigned char> last_frame;
        unsigned written = 0;
        while (!stop.stop_requested())
        {
            std::optional<Frame> frame;
            std::optional<unsigned> frame_count;
            {
                std::unique_lock lock(m_mutex);
                if (!m_work.wait(lock, stop, [this] { return m_pending.has_value() || m_frame_count.has_value(); }))
                    break;
                frame = std::exchange(m_pending, std::nullopt);
                frame_count = m_frame_count;
            }

            // Fill missed frame slots with the previous image to preserve wall-clock playback
            if (frame)
            {
                const auto& fill = last_frame.empty() ? frame->pixels : last_frame;
                while (written < frame->slot && !stop.stop_requested())
                {
                    encoder.write_frame(fill);
                    ++written;
                }
                if (stop.stop_requested())
                    break;
                encoder.write_frame(frame->pixels);
                ++written;
                last_frame = std::move(frame->pixels);
            }

            if (frame_count)
            {
                while (written < *frame_count && !last_frame.empty() && !stop.stop_requested())
                {
                    encoder.write_frame(last_frame);
                    ++written;
                }
                if (stop.stop_requested())
                    break;
                encoder.finish();
                break;
            }
        }
    }
    catch (const std::exception& failure)
    {
        error = failure.what();
    }

    const std::scoped_lock lock(m_mutex);
    m_result = std::move(error);
}

} // namespace omega_editor
