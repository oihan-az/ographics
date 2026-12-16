#ifndef OMEGA_EDITOR_VISUALIZATION_COLORS_HPP
#define OMEGA_EDITOR_VISUALIZATION_COLORS_HPP

#include <omega_editor/ui/semantic_colors.hpp>

#include <imgui.h>

#include <array>
#include <cstddef>

namespace omega_editor::visualization_colors
{

constexpr ImVec4 from_hex(unsigned int hex)
{
    return ImVec4(float((hex >> 16) & 0xFF) / 255.0f, float((hex >> 8) & 0xFF) / 255.0f, float(hex & 0xFF) / 255.0f,
                  1.0f);
}

inline ImU32 u32(ImVec4 color, float opacity = 1.0f)
{
    color.w *= opacity;
    return ImGui::GetColorU32(color);
}

// General data visualization
inline constexpr ImVec4 blue = from_hex(0x7299D9);
inline constexpr ImVec4 cyan = from_hex(0x64BCD1);
inline constexpr ImVec4 teal = from_hex(0x5CB8A6);
inline constexpr ImVec4 green = from_hex(0x78B68B);
inline constexpr ImVec4 violet = from_hex(0xAA8DD8);
inline constexpr ImVec4 pink = from_hex(0xCE8DB6);
inline constexpr ImVec4 orange = from_hex(0xE69B59);
inline constexpr ImVec4 neutral = from_hex(0xA0A7B2);

inline constexpr std::array categorical{blue, orange, teal, violet, green, pink, cyan, neutral};

inline ImVec4 category(std::size_t index)
{
    return categorical[index % categorical.size()];
}

inline ImVec4 memory_utilization(double fraction)
{
    if (fraction >= 0.95)
        return semantic_colors::error;

    if (fraction >= 0.80)
        return semantic_colors::warning;

    return cyan;
}

} // namespace omega_editor::visualization_colors

#endif // OMEGA_EDITOR_VISUALIZATION_COLORS_HPP
