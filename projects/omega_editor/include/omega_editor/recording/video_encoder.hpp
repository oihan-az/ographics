#ifndef OMEGA_EDITOR_VIDEO_ENCODER_HPP
#define OMEGA_EDITOR_VIDEO_ENCODER_HPP

#include <filesystem>
#include <memory>
#include <span>

namespace omega_editor
{

struct VideoExtent
{
    unsigned width;
    unsigned height;

    bool operator==(const VideoExtent&) const = default;
};

enum class VideoPixelFormat
{
    Rgba,
    Bgra
};

class VideoEncoder
{
  public:
    VideoEncoder(const std::filesystem::path& executable, const std::filesystem::path& output, VideoExtent source,
                 VideoExtent target, int fps, VideoPixelFormat format = VideoPixelFormat::Rgba,
                 bool preserve_aspect = false);
    ~VideoEncoder();

    void write_frame(std::span<const unsigned char> rgba);
    void finish();

  private:
    struct Process;
    std::unique_ptr<Process> m_process;
    std::size_t m_frame_bytes;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_VIDEO_ENCODER_HPP
