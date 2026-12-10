#ifndef OMEGA_EDITOR_STYLE_HPP
#define OMEGA_EDITOR_STYLE_HPP

#include <imgui.h>

#include <cstdint>

struct ImGuiStyle;

namespace omega_editor
{

namespace Style
{

    namespace Colors
    {
        inline ImVec4 from_hex(uint32_t hex, float alpha = 1.0f)
        {
            return ImVec4(
                static_cast<float>((hex >> 16) & 0xFF) / 255.0f,
                static_cast<float>((hex >> 8)  & 0xFF) / 255.0f,
                static_cast<float>( hex        & 0xFF) / 255.0f,
                alpha
            );
        }

        // Surfaces
        inline const ImVec4 Background      = from_hex(0x141619);
        inline const ImVec4 Panel           = from_hex(0x1B1E22);
        inline const ImVec4 Surface         = from_hex(0x23262B);
        inline const ImVec4 Elevated        = from_hex(0x2B2F35);
        inline const ImVec4 Hovered         = from_hex(0x343940);
        inline const ImVec4 Active          = from_hex(0x3E454E);

        // Borders
        inline const ImVec4 Border          = from_hex(0x363B43);
        inline const ImVec4 BorderStrong    = from_hex(0x494F59);
        inline const ImVec4 Separator       = from_hex(0x30343A);

        // Typography
        inline const ImVec4 Text            = from_hex(0xE1E4E9);
        inline const ImVec4 TextSecondary   = from_hex(0xA0A7B2);
        inline const ImVec4 TextDisabled    = from_hex(0x626973);

        // Accent
        inline const ImVec4 Accent          = from_hex(0x7299D9);
        inline const ImVec4 AccentHovered   = from_hex(0x8AADE6);
        inline const ImVec4 AccentActive    = from_hex(0x5D82BD);

        // Selection
        inline const ImVec4 Selection       = from_hex(0x304563);
        inline const ImVec4 SelectionActive = from_hex(0x3C5578);
        inline const ImVec4 SelectionDimmed = from_hex(0x293647);

        // Semantic colors
        inline const ImVec4 Success         = from_hex(0x78B68B);
        inline const ImVec4 Warning         = from_hex(0xD8AF68);
        inline const ImVec4 Error           = from_hex(0xD97575);
        inline const ImVec4 Information     = Accent;

        // Coordinate axes
        inline const ImVec4 AxisX           = from_hex(0xD97575);
        inline const ImVec4 AxisY           = from_hex(0x78B68B);
        inline const ImVec4 AxisZ           = from_hex(0x7299D9);
        inline const ImVec4 AxisW           = from_hex(0xB2A5D3);

        // Miscellaneous
        inline const ImVec4 Transparent     = from_hex(0x000000, 0.0f);
    }

    void apply(ImGuiStyle& style);

} //  namespace Style

} // namespace omega_editor

#endif // OMEGA_EDITOR_STYLE_HPP