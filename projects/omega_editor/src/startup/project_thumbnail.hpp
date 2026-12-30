#ifndef OMEGA_EDITOR_PROJECT_THUMBNAIL_HPP
#define OMEGA_EDITOR_PROJECT_THUMBNAIL_HPP

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega_editor/recording/video_encoder.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <stdexcept>
#include <vector>

namespace omega_editor::project_thumbnail
{

// One fixed-size, top-left origin, uncompressed BGR TGA per project
// Only accept this exact layout. Never allocate from file-provided dimensions
inline constexpr unsigned width = 192;
inline constexpr unsigned height = 108;
inline constexpr std::array<unsigned char, 18> header{0, 0, 2, 0,     0, 0,      0, 0,  0,
                                                      0, 0, 0, width, 0, height, 0, 24, 0x20};
inline constexpr auto filename = "viewport.tga";

inline void save(const std::filesystem::path& directory, std::span<const unsigned char> frame, VideoExtent source,
                 VideoExtent viewport, VideoPixelFormat format)
{
    if (!source.width || !source.height || !viewport.width || !viewport.height || frame.size() % 4 != 0 ||
        frame.size() / 4 != uint64_t(source.width) * source.height)
        throw std::invalid_argument("Invalid project thumbnail frame");

    // Presentation scales the entire scene image into the viewport. Fit that
    // displayed aspect into the tile without cropping the camera's field of view
    const double scale = std::min(double(width) / viewport.width, double(height) / viewport.height);
    const auto w = std::clamp(static_cast<unsigned>(std::lround(viewport.width * scale)), 1u, width);
    const auto h = std::clamp(static_cast<unsigned>(std::lround(viewport.height * scale)), 1u, height);
    std::vector<unsigned char> pixels(width * height * 3, 20);
    const unsigned red = format == VideoPixelFormat::Bgra ? 2 : 0;
    for (unsigned y = 0; y < h; ++y)
    {
        const auto top = uint64_t(y) * source.height / h;
        const auto bottom = std::max(top + 1, uint64_t(y + 1) * source.height / h);
        for (unsigned x = 0; x < w; ++x)
        {
            const auto left = uint64_t(x) * source.width / w;
            const auto right = std::max(left + 1, uint64_t(x + 1) * source.width / w);
            uint64_t b = 0, g = 0, r = 0;
            for (auto row = top; row < bottom; ++row)
            {
                auto* p = frame.data() + 4 * (row * source.width + left);
                for (auto col = left; col < right; ++col, p += 4)
                {
                    b += p[2 - red];
                    g += p[1];
                    r += p[red];
                }
            }
            const auto count = (right - left) * (bottom - top);
            const auto offset = ((y + (height - h) / 2) * width + x + (width - w) / 2) * 3;
            pixels[offset] = static_cast<unsigned char>((b + count / 2) / count);
            pixels[offset + 1] = static_cast<unsigned char>((g + count / 2) / count);
            pixels[offset + 2] = static_cast<unsigned char>((r + count / 2) / count);
        }
    }

    std::filesystem::create_directories(directory);
    if (!std::filesystem::is_directory(std::filesystem::symlink_status(directory)))
        throw std::runtime_error("Invalid project metadata directory");
    omega::AtomicFileWriter writer(directory / filename);
    writer.stream().write(reinterpret_cast<const char*>(header.data()), header.size());
    writer.stream().write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
    writer.commit();
}

inline std::vector<unsigned char> load(const std::filesystem::path& manifest)
{
    const auto directory = manifest.parent_path() / ".omega";
    const auto file = directory / filename;
    std::error_code ec;
    if (!std::filesystem::is_directory(std::filesystem::symlink_status(directory, ec)) ||
        !std::filesystem::is_regular_file(std::filesystem::symlink_status(file, ec)) ||
        std::filesystem::file_size(file, ec) != header.size() + width * height * 3)
        return {};

    std::ifstream input(file, std::ios::binary);
    std::array<unsigned char, header.size()> prefix{};
    if (!input.read(reinterpret_cast<char*>(prefix.data()), prefix.size()) || prefix != header)
        return {};

    std::vector<unsigned char> pixels(width * height * 4);
    if (!input.read(reinterpret_cast<char*>(pixels.data()), width * height * 3))
        return {};
    // Expand BGR in place from the end to avoid overwriting unread pixels
    for (unsigned i = width * height; i-- > 0;)
    {
        const auto b = pixels[i * 3];
        const auto g = pixels[i * 3 + 1];
        const auto r = pixels[i * 3 + 2];
        pixels[i * 4] = r;
        pixels[i * 4 + 1] = g;
        pixels[i * 4 + 2] = b;
        pixels[i * 4 + 3] = 255;
    }
    return pixels;
}

} // namespace omega_editor::project_thumbnail

#endif // OMEGA_EDITOR_PROJECT_THUMBNAIL_HPP
