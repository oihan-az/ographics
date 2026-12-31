#ifndef OMEGA_EDITOR_LIVE_VIDEO_HPP
#define OMEGA_EDITOR_LIVE_VIDEO_HPP

#include <omega_editor/recording/video_encoder.hpp>

#include <condition_variable>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace omega_editor
{

class LiveVideo
{
  public:
    LiveVideo(const std::filesystem::path& executable, const std::filesystem::path& destination, VideoExtent source,
              VideoExtent target, int fps, VideoPixelFormat format, VideoExtent display);

    void submit(unsigned slot, std::span<const unsigned char> pixels);
    void finish(unsigned frame_count);
    void cancel();
    std::optional<std::string> result() const;

  private:
    struct Frame
    {
        unsigned slot;
        std::vector<unsigned char> pixels;
    };

    void encode(std::stop_token stop, const std::filesystem::path& executable, const std::filesystem::path& destination,
                VideoExtent source, VideoExtent target, int fps, VideoPixelFormat format, VideoExtent display);

    mutable std::mutex m_mutex;
    std::condition_variable_any m_work;
    std::optional<Frame> m_pending;
    std::optional<unsigned> m_frame_count;
    std::optional<std::string> m_result;
    std::jthread m_worker;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_LIVE_VIDEO_HPP
