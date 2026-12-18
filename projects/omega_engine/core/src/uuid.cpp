#include <omega/core/uuid.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>

namespace omega
{

std::string generate_uuid()
{
    std::random_device random;
    std::uniform_int_distribution<uint32_t> distribution(0, 255);

    std::array<uint8_t, 16> bytes{};
    for (auto& byte : bytes)
        byte = static_cast<uint8_t>(distribution(random));

    // RFC 9562 UUID version 4, with the standard variant
    bytes[6] = static_cast<uint8_t>((bytes[6] & 0x0f) | 0x40);
    bytes[8] = static_cast<uint8_t>((bytes[8] & 0x3f) | 0x80);

    constexpr std::string_view hex = "0123456789abcdef";

    std::string id;
    id.reserve(36);
    for (size_t i = 0; i < bytes.size(); ++i)
    {
        if (i == 4 || i == 6 || i == 8 || i == 10)
            id += '-';

        id += hex[bytes[i] >> 4];
        id += hex[bytes[i] & 0x0f];
    }

    return id;
}

bool is_canonical_uuid(std::string_view id)
{
    if (id.size() != 36)
        return false;

    for (size_t i = 0; i < id.size(); ++i)
    {
        const char value = id[i];
        if (i == 8 || i == 13 || i == 18 || i == 23)
        {
            if (value != '-')
                return false;
        }
        else
        {
            if (!((value >= '0' && value <= '9') || (value >= 'a' && value <= 'f')))
                return false;
        }
    }

    return true;
}

} // namespace omega
