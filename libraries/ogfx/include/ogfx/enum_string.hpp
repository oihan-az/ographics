#ifndef OGFX_ENUM_STRING_HPP
#define OGFX_ENUM_STRING_HPP

#include <magic_enum/magic_enum.hpp>
#include <magic_enum/magic_enum_flags.hpp>

#include <string>
#include <type_traits>

namespace ogfx
{

template <typename TEnum> std::string to_string_enum(TEnum value)
{
    static_assert(std::is_enum_v<TEnum>, "Expected an enum type");

    const auto name = magic_enum::enum_name(value);
    if (name.empty())
        return "Unknown";

    return std::string(name);
}

template <typename TEnum> std::string to_string_bitmask(TEnum value)
{
    static_assert(std::is_enum_v<TEnum>, "Expected an enum type");

    auto name = magic_enum::enum_flags_name<TEnum>(value);
    if (name.empty())
    {
        using Underlying = std::underlying_type_t<TEnum>;
        return "Unknown(" + std::to_string(static_cast<Underlying>(value)) + ")";
    }

    return std::string(name);
}

} // namespace ogfx

#endif // OGFX_ENUM_STRING_HPP
