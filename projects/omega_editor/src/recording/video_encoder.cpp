#include <omega_editor/recording/video_encoder.hpp>

#include <omega/core/filesystem/temporary_directory.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif // !defined(NOMINMAX)
#include <windows.h>
#endif // _WIN32

namespace omega_editor
{

const CaptureFormat* capture_format(const std::filesystem::path& output)
{
    const auto extension = output.extension().u8string();
    std::string ext(extension.begin(), extension.end());
    for (auto& ch : ext)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (ext == ".jpeg")
        ext = ".jpg";
    for (const auto& format : video_formats)
        if (ext == format.extension)
            return &format;
    for (const auto& format : image_formats)
        if (ext == format.extension)
            return &format;
    return nullptr;
}

VideoExtent capture_content_extent(VideoExtent target, VideoExtent display, bool video)
{
    if (!display.width || !display.height || display == target)
        return target;

    const double scale = std::min(static_cast<double>(target.width) / display.width,
                                  static_cast<double>(target.height) / display.height);
    const unsigned step = video && target.width % 2 == 0 && target.height % 2 == 0 ? 2u : 1u;
    const auto fit = [scale, step](unsigned value, unsigned limit)
    {
        const auto units = static_cast<unsigned>(std::round(value * scale / step));
        return std::min(limit, std::max(1u, units) * step);
    };
    return {fit(display.width, target.width), fit(display.height, target.height)};
}

namespace
{

std::wstring dimensions(VideoExtent size)
{
    return std::to_wstring(size.width) + L"x" + std::to_wstring(size.height);
}

// Keep the filter and codec selection independent of the platform process API
[[maybe_unused]] std::wstring capture_arguments(const std::filesystem::path& output, VideoExtent source,
                                                VideoExtent target, int fps, VideoPixelFormat pixels,
                                                VideoExtent display)
{
    const auto* format = capture_format(output);
    if (!format || !source.width || !source.height || !target.width || !target.height || fps < 1)
        throw std::invalid_argument("Invalid capture format or dimensions");

    std::wstring args = L" -hide_banner -loglevel error -nostdin -n -f rawvideo -pixel_format ";
    args += pixels == VideoPixelFormat::Bgra ? L"bgra" : L"rgba";
    args += L" -video_size " + dimensions(source) + L" -framerate " + std::to_wstring(fps) + L" -i pipe:0 -an -vf ";
    const std::string_view codec = format->encoder;
    const bool video = codec == "libx264" || codec == "libvpx-vp9";
    const bool live = display.width && display.height;
    const auto fitted = capture_content_extent(target, display, video);
    if (fitted != source)
        args += L"scale=" + std::to_wstring(fitted.width) + L":" + std::to_wstring(fitted.height) + L":flags=lanczos,";
    args += L"setsar=1";
    if (fitted != target)
        args +=
            L",pad=" + std::to_wstring(target.width) + L":" + std::to_wstring(target.height) + L":(ow-iw)/2:(oh-ih)/2";
    // Odd framebuffer sizes need 4:4:4 to preserve every pixel with H.264
    const auto pixel_format = target.width % 2 || target.height % 2 ? L" -pix_fmt yuv444p" : L" -pix_fmt yuv420p";

    if (codec == "libx264")
    {
        args += L" -c:v libx264 -preset fast -crf 18";
        args += pixel_format;
        if (std::string_view(format->extension) == ".mp4")
            args += L" -movflags +faststart";
    }
    else if (codec == "libvpx-vp9")
    {
        args += L" -c:v libvpx-vp9 -b:v 0 -crf 28 -row-mt 1";
        args += pixel_format;
        args += live ? L" -deadline realtime -cpu-used 6" : L" -deadline good -cpu-used 4";
    }
    else if (codec == "png")
        args += L" -frames:v 1 -c:v png -pix_fmt rgb24 -f image2 -update 1";
    else if (codec == "mjpeg")
        args += L" -frames:v 1 -c:v mjpeg -q:v 2 -pix_fmt yuvj444p -f image2 -update 1";
    else if (codec == "libwebp")
        // Ignore the unused alpha channel in the opaque capture
        args += L",format=bgra,lutrgb=a=255 -frames:v 1 -c:v libwebp -lossless 1 -pix_fmt bgra -f webp";
    else
        throw std::invalid_argument("Unsupported capture encoder");
    return args;
}

#ifdef _WIN32

class Handle
{
  public:
    explicit Handle(HANDLE value = nullptr) : m_value(value) {}
    ~Handle() { reset(); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;

    HANDLE get() const { return m_value; }
    void reset(HANDLE value = nullptr)
    {
        if (m_value && m_value != INVALID_HANDLE_VALUE)
            CloseHandle(m_value);
        m_value = value;
    }

  private:
    HANDLE m_value;
};

#endif // _WIN32

} // namespace

#ifdef _WIN32
struct VideoEncoder::Process
{
    Process(const std::filesystem::path& executable, const std::filesystem::path& output, VideoExtent source,
            VideoExtent target, int fps, VideoPixelFormat format, VideoExtent display)
        : destination(output), staging(output.parent_path()), file(staging.path() / "capture")
    {
        file.replace_extension(output.extension());
        SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        HANDLE read_end = nullptr;
        HANDLE write_end = nullptr;
        if (!CreatePipe(&read_end, &write_end, &inherit, 0))
            throw std::runtime_error("Could not create the FFmpeg input pipe");

        Handle child_input(read_end);
        input.reset(write_end);
        if (!SetHandleInformation(input.get(), HANDLE_FLAG_INHERIT, 0))
            throw std::runtime_error("Could not configure the FFmpeg input pipe");

        const auto log_path = staging.path() / "ffmpeg.log";
        Handle log(CreateFileW(log_path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit,
                               CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
        if (log.get() == INVALID_HANDLE_VALUE)
            throw std::runtime_error("Could not open the FFmpeg log");

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = child_input.get();
        startup.hStdOutput = log.get();
        startup.hStdError = log.get();

        std::wstring command = L"\"" + executable.native() + L"\"" +
                               capture_arguments(output, source, target, fps, format, display) + L" \"" +
                               file.native() + L"\"";

        PROCESS_INFORMATION process{};
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
                            nullptr, &startup, &process))
            throw std::runtime_error("Could not start FFmpeg (Windows error " + std::to_string(GetLastError()) +
                                     "). Use Locate FFmpeg to choose a working executable");

        child.reset(process.hProcess);
        Handle thread(process.hThread);
    }

    ~Process()
    {
        input.reset();
        if (child.get() && WaitForSingleObject(child.get(), 0) == WAIT_TIMEOUT)
        {
            TerminateProcess(child.get(), 1);
            WaitForSingleObject(child.get(), INFINITE);
        }
    }

    std::filesystem::path destination;
    omega::TemporaryDirectory staging;
    std::filesystem::path file;
    Handle input;
    Handle child;
};

VideoEncoder::VideoEncoder(const std::filesystem::path& executable, const std::filesystem::path& output,
                           VideoExtent source, VideoExtent target, int fps, VideoPixelFormat format,
                           VideoExtent display)
    : m_process(std::make_unique<Process>(executable, output, source, target, fps, format, display)),
      m_frame_bytes(static_cast<std::size_t>(source.width) * source.height * 4)
{
}

void VideoEncoder::write_frame(std::span<const unsigned char> rgba)
{
    if (rgba.size() != m_frame_bytes)
        throw std::runtime_error("Scene frame size changed during export");

    while (!rgba.empty())
    {
        const auto count = static_cast<DWORD>(rgba.size());
        DWORD written = 0;
        if (!WriteFile(m_process->input.get(), rgba.data(), count, &written, nullptr) || written == 0)
            throw std::runtime_error("FFmpeg stopped accepting frames. Check the encoder and available disk space");
        rgba = rgba.subspan(written);
    }
}

void VideoEncoder::finish()
{
    m_process->input.reset();
    DWORD result = 1;
    if (WaitForSingleObject(m_process->child.get(), 60000) != WAIT_OBJECT_0 ||
        !GetExitCodeProcess(m_process->child.get(), &result) || result != 0)
        throw std::runtime_error("FFmpeg could not finalize the capture");

    if (!MoveFileW(m_process->file.c_str(), m_process->destination.c_str()))
        throw std::runtime_error("Could not save the capture. Check the destination and choose an unused filename");
}

#else
struct VideoEncoder::Process
{
};

VideoEncoder::VideoEncoder(const std::filesystem::path&, const std::filesystem::path&, VideoExtent, VideoExtent, int,
                           VideoPixelFormat, VideoExtent)
    : m_frame_bytes(0)
{
    throw std::runtime_error("Capture requires Windows and FFmpeg");
}
void VideoEncoder::write_frame(std::span<const unsigned char>) {}
void VideoEncoder::finish() {}
#endif // _WIN32

VideoEncoder::~VideoEncoder() = default;

} // namespace omega_editor
