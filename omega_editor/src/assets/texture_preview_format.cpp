#include <omega_editor/assets/texture_preview_format.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace
{

template <typename T> T read_component(const std::byte* data)
{
    T value{};
    std::memcpy(&value, data, sizeof(T));
    return value;
}

float decode_half(uint16_t value)
{
    const uint32_t sign = value >> 15;
    const uint32_t exponent = (value >> 10) & 0x1Fu;
    const uint32_t mantissa = value & 0x3FFu;

    float result = 0.0f;

    if (exponent == 0)
        result = std::ldexp(static_cast<float>(mantissa), -24);
    else if (exponent == 31)
        result = mantissa == 0 ? std::numeric_limits<float>::infinity() : std::numeric_limits<float>::quiet_NaN();
    else
        result = std::ldexp(1.0f + static_cast<float>(mantissa) / 1024.0f, static_cast<int>(exponent) - 15);

    return sign ? -result : result;
}

double decode_component(const std::byte* data, uint32_t size, omega_editor::PreviewComponentType type)
{
    using Type = omega_editor::PreviewComponentType;

    switch (type)
    {
    case Type::UNorm:
    case Type::UInt:
    {
        switch (size)
        {
        case 1:
            return double(read_component<uint8_t>(data)) / 255.0;

        case 2:
            return double(read_component<uint16_t>(data)) / 65535.0;

        case 4:
            return double(read_component<uint32_t>(data)) / 4294967295.0;
        }

        break;
    }

    case Type::SNorm:
    {
        double value = 0.0;

        switch (size)
        {
        case 1:
            value = double(read_component<int8_t>(data)) / 127.0;
            break;

        case 2:
            value = double(read_component<int16_t>(data)) / 32767.0;
            break;

        case 4:
            value = double(read_component<int32_t>(data)) / 2147483647.0;
            break;
        }

        return std::clamp(value, -1.0, 1.0) * 0.5 + 0.5;
    }

    case Type::SInt:
    {
        switch (size)
        {
        case 1:
            return (double(read_component<int8_t>(data)) + 128.0) / 255.0;

        case 2:
            return (double(read_component<int16_t>(data)) + 32768.0) / 65535.0;

        case 4:
            return (double(read_component<int32_t>(data)) + 2147483648.0) / 4294967295.0;
        }

        break;
    }

    case Type::Float:
    {
        switch (size)
        {
        case 2:
            return decode_half(read_component<uint16_t>(data));

        case 4:
            return read_component<float>(data);
        }

        break;
    }

    case Type::Depth24Stencil8:
    {
        const uint32_t packed = read_component<uint32_t>(data);
        const uint32_t depth = packed >> 8;

        return double(depth) / 16777215.0;
    }

    case Type::Depth32FloatStencil8:
    {
        return read_component<float>(data);
    }
    }

    return 0.0;
}

uint8_t to_preview_component(double value)
{
    if (std::isnan(value))
        return 0;

    return static_cast<uint8_t>(std::lround(std::clamp(value, 0.0, 1.0) * 255.0));
}

} // namespace

namespace omega_editor
{

PreviewFormat get_preview_format(ogfx::Format format)
{
    using Format = ogfx::Format;
    using Type = PreviewComponentType;

    switch (format)
    {
    // 8-bit normalized
    case Format::R8_UNORM:
        return {1, 1, Type::UNorm};

    case Format::RG8_UNORM:
        return {2, 1, Type::UNorm};

    case Format::RGB8_UNORM:
        return {3, 1, Type::UNorm};

    case Format::RGBA8_UNORM:
    case Format::RGBA8_SRGB:
        return {4, 1, Type::UNorm};

    case Format::BGRA8_UNORM:
    case Format::BGRA8_SRGB:
        return {4, 1, Type::UNorm, true};

    // 16-bit normalized
    case Format::R16_UNORM:
        return {1, 2, Type::UNorm};

    case Format::RG16_UNORM:
        return {2, 2, Type::UNorm};

    case Format::RGB16_UNORM:
        return {3, 2, Type::UNorm};

    case Format::RGBA16_UNORM:
        return {4, 2, Type::UNorm};

    // 16-bit floating point
    case Format::RG16_FLOAT:
        return {2, 2, Type::Float};

    case Format::RGBA16_FLOAT:
        return {4, 2, Type::Float};

    // 32-bit floating point
    case Format::R32_FLOAT:
        return {1, 4, Type::Float};

    case Format::RG32_FLOAT:
        return {2, 4, Type::Float};

    case Format::RGB32_FLOAT:
        return {3, 4, Type::Float};

    case Format::RGBA32_FLOAT:
        return {4, 4, Type::Float};

    // Depth
    case Format::D16_UNORM:
        return {1, 2, Type::UNorm};

    case Format::D32_FLOAT:
        return {1, 4, Type::Float};

    // Combined depth-stencil
    case Format::D24_UNORM_S8_UINT:
        return {1, 4, Type::Depth24Stencil8};

    case Format::D32_FLOAT_S8_UINT:
        return {1, 8, Type::Depth32FloatStencil8};

    case Format::Undefined:
    default:
        return {};
    }
}

PreviewPixel decode_preview_pixel(const std::byte* data, const PreviewFormat& format)
{
    PreviewPixel result{0, 0, 0, 255};

    for (uint32_t channel = 0; channel < format.channels; ++channel)
    {
        const double value =
            decode_component(data + channel * format.component_size, format.component_size, format.type);
        result[channel] = to_preview_component(value);
    }

    // Display single-channel textures as grayscale
    if (format.channels == 1)
    {
        result[1] = result[0];
        result[2] = result[0];
    }

    if (format.bgra)
        std::swap(result[0], result[2]);

    return result;
}

} // namespace omega_editor
