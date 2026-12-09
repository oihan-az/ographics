#ifndef OMEGA_EDITOR_WIDGET_ASSET_THUMBNAIL_HPP
#define OMEGA_EDITOR_WIDGET_ASSET_THUMBNAIL_HPP

#include <imgui.h>

#include <algorithm>
#include <optional>

namespace omega_editor::widgets
{

inline void draw_asset_thumbnail(ImDrawList& draw, const ImVec2& min, const ImVec2& max,
                                 std::optional<ImTextureID> texture, float aspect_ratio)
{
    const float width = max.x - min.x;
    const float height = max.y - min.y;

    if (width <= 0.0f || height <= 0.0f)
        return;

    draw.AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), 4.0f);

    if (!texture.has_value())
    {
        const char* label = "No Preview";
        const ImVec2 text_size = ImGui::CalcTextSize(label);

        const ImVec2 text_pos{min.x + (width - text_size.x) * 0.5f, min.y + (height - text_size.y) * 0.5f};

        draw.PushClipRect(min, max, true);
        draw.AddText(text_pos, ImGui::GetColorU32(ImGuiCol_TextDisabled), label);
        draw.PopClipRect();

        return;
    }

    // Fit the image inside the thumbnail while preserving its aspect ratio
    aspect_ratio = std::max(aspect_ratio, 0.0001f);

    float image_width = width;
    float image_height = image_width / aspect_ratio;

    if (image_height > height)
    {
        image_height = height;
        image_width = image_height * aspect_ratio;
    }

    const ImVec2 image_min{min.x + (width - image_width) * 0.5f, min.y + (height - image_height) * 0.5f};

    const ImVec2 image_max{image_min.x + image_width, image_min.y + image_height};

    // Checkerboard background for transparent textures.
    constexpr float checker_size = 8.0f;

    const ImU32 checker_light = IM_COL32(85, 85, 85, 255);
    const ImU32 checker_dark = IM_COL32(55, 55, 55, 255);

    draw.PushClipRect(image_min, image_max, true);

    for (int y = 0; y * checker_size < image_height; ++y)
    {
        for (int x = 0; x * checker_size < image_width; ++x)
        {
            const ImVec2 checker_min{image_min.x + x * checker_size, image_min.y + y * checker_size};

            const ImVec2 checker_max{std::min(checker_min.x + checker_size, image_max.x),
                                     std::min(checker_min.y + checker_size, image_max.y)};

            draw.AddRectFilled(checker_min, checker_max, (x + y) % 2 == 0 ? checker_light : checker_dark);
        }
    }

    draw.AddImage(*texture, image_min, image_max);

    draw.PopClipRect();
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_WIDGET_ASSET_THUMBNAIL_HPP