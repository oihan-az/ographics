#ifndef OMEGA_EDITOR_VIDEO_ENCODER_HPP
#define OMEGA_EDITOR_VIDEO_ENCODER_HPP

#include <array>
#include <filesystem>
#include <string>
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

// Shared by the capture preview and the FFmpeg filter builder
VideoExtent capture_content_extent(VideoExtent target, VideoExtent display, bool video);

enum class VideoPixelFormat
{
    Rgba,
    Bgra
};

struct CaptureFormat
{
    const char* label;
    const char* extension;
    const char* encoder;
};

inline constexpr std::array video_formats{CaptureFormat{"MP4 (H.264)", ".mp4", "libx264"},
                                          CaptureFormat{"WebM (VP9)", ".webm", "libvpx-vp9"},
                                          CaptureFormat{"MKV (H.264)", ".mkv", "libx264"}};

inline constexpr std::array image_formats{CaptureFormat{"PNG", ".png", "png"}, CaptureFormat{"JPEG", ".jpg", "mjpeg"},
                                          CaptureFormat{"WebP (lossless)", ".webp", "libwebp"}};

const CaptureFormat* capture_format(const std::filesystem::path& output);

class VideoEncoder
{
  public:
    VideoEncoder(const std::filesystem::path& executable, const std::filesystem::path& output, VideoExtent source,
                 VideoExtent target, int fps, VideoPixelFormat format = VideoPixelFormat::Rgba,
                 VideoExtent display = {});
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
