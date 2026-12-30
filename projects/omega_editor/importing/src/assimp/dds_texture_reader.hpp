#ifndef OMEGA_IMPORTING_DDS_TEXTURE_READER_HPP
#define OMEGA_IMPORTING_DDS_TEXTURE_READER_HPP

#include <omega_importing/texture/texture_builder.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace omega::importing::dds
{
// Supported legacy formats: little-endian BC1, BC3 and ATI2 (unsigned BC5)
// Read the full resolution base level. Omega builds the mip chain on upload
inline uint64_t unpack(const uint8_t* src, unsigned count)
{
    uint64_t result = 0;
    for (unsigned i = 0; i < count; ++i)
        result |= uint64_t(src[i]) << (8 * i);
    return result;
}

inline std::array<uint8_t, 16> scalar_block(const uint8_t* block)
{
    const unsigned a = block[0], b = block[1];
    unsigned palette[8] = {a, b, 0, 0, 0, 0, 0, 255};
    const unsigned d = a > b ? 7 : 5;
    for (unsigned i = 1; i < d; ++i)
        palette[i + 1] = ((d - i) * a + i * b + d / 2) / d;

    std::array<uint8_t, 16> result{};
    const auto selectors = unpack(block + 2, 6);
    for (unsigned i = 0; i < 16; ++i)
        result[i] = static_cast<uint8_t>(palette[(selectors >> (3 * i)) & 7]);
    return result;
}

using Pixel = std::array<uint8_t, 4>;
inline Pixel rgb565(unsigned value)
{
    const unsigned r = value >> 11, g = (value >> 5) & 63, b = value & 31;
    return {uint8_t((r << 3) | (r >> 2)), uint8_t((g << 2) | (g >> 4)), uint8_t((b << 3) | (b >> 2)), 255};
}

inline std::array<Pixel, 16> decode(const uint8_t* block, bool bc1, bool normal, bool invert_green)
{
    std::array<Pixel, 16> pixels{};
    if (normal)
    {
        const auto red = scalar_block(block);
        const auto green = scalar_block(block + 8);
        for (unsigned i = 0; i < 16; ++i)
        {
            const float x = red[i] / 127.5f - 1.0f;
            const float y = green[i] / 127.5f - 1.0f;
            const float z = std::sqrt(std::max(0.0f, 1.0f - x * x - y * y));
            pixels[i] = {red[i], invert_green ? uint8_t(255 - green[i]) : green[i], uint8_t(128.0f + 127.5f * z), 255};
        }
        return pixels;
    }

    const auto* rgb = block + (bc1 ? 0 : 8);
    const auto a = unsigned(unpack(rgb, 2)), b = unsigned(unpack(rgb + 2, 2));
    Pixel palette[4] = {rgb565(a), rgb565(b), {0, 0, 0, 255}, {}};
    for (unsigned c = 0; c < 3; ++c)
    {
        const int x = palette[0][c], y = palette[1][c];
        if (bc1 && a <= b)
            palette[2][c] = uint8_t((x + y) / 2);
        else
        {
            palette[2][c] = uint8_t((2 * x + y) / 3);
            palette[3][c] = uint8_t((x + 2 * y) / 3);
            palette[3][3] = 255;
        }
    }
    const auto selectors = unpack(rgb + 4, 4);
    const auto alpha = bc1 ? std::array<uint8_t, 16>{} : scalar_block(block);
    for (unsigned i = 0; i < 16; ++i)
    {
        pixels[i] = palette[(selectors >> (2 * i)) & 3];
        if (!bc1)
            pixels[i][3] = alpha[i];
    }
    return pixels;
}

inline TextureAsset read_dds(const std::filesystem::path& path, bool invert_green)
{
    std::ifstream input(path, std::ios::binary);
    uint8_t h[128]{};
    if (!input.read(reinterpret_cast<char*>(h), sizeof h) || unpack(h, 4) != 0x20534444 || unpack(h + 4, 4) != 124 ||
        unpack(h + 76, 4) != 32 || unpack(h + 112, 4) != 0)
        throw std::runtime_error("Invalid DDS: " + path.string());
    const uint32_t width = uint32_t(unpack(h + 16, 4)), height = uint32_t(unpack(h + 12, 4));
    const auto code = unpack(h + 84, 4);
    const bool bc1 = code == 0x31545844, normal = code == 0x32495441;
    if ((!bc1 && !normal && code != 0x35545844) || !width || !height || width > 16384 || height > 16384)
        throw std::runtime_error("Unsupported DDS: " + path.string());

    const size_t stride = bc1 ? 8 : 16;
    std::vector<uint8_t> row(((width + 3) / 4) * stride);
    if (std::filesystem::file_size(path) < 128 + row.size() * ((height + 3) / 4))
        throw std::runtime_error("Incomplete DDS: " + path.string());
    std::vector<std::byte> data(size_t(width) * height * 4);
    for (uint32_t y = 0; y < height; y += 4)
    {
        if (!input.read(reinterpret_cast<char*>(row.data()), static_cast<std::streamsize>(row.size())))
            throw std::runtime_error("Truncated DDS: " + path.string());
        for (uint32_t x = 0; x < width; x += 4)
        {
            const auto pixels = decode(row.data() + (x / 4) * stride, bc1, normal, invert_green);
            for (unsigned j = 0; j < 4 && y + j < height; ++j)
                for (unsigned i = 0; i < 4 && x + i < width; ++i)
                    for (unsigned c = 0; c < 4; ++c)
                        data[4 * ((y + j) * width + x + i) + c] = std::byte{pixels[j * 4 + i][c]};
        }
    }
    return make_texture_2d(width, height, ogfx::Format::RGBA8_UNORM, std::move(data));
}
} // namespace omega::importing::dds

#endif // OMEGA_IMPORTING_DDS_TEXTURE_READER_HPP
