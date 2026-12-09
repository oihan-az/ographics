#include <omega_editor/panels/texture_assets_panel.hpp>

#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>

#include <omega/texture/gpu_texture_system.hpp>
#include <omega/texture/texture_system.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstdio>

namespace
{

const char* texture_state_name(omega::GpuTextureState state)
{
    switch (state)
    {
    case omega::GpuTextureState::NotResident:
        return "Not Resident";

    case omega::GpuTextureState::UploadPending:
        return "Pending";

    case omega::GpuTextureState::Uploading:
        return "Uploading";

    case omega::GpuTextureState::Resident:
        return "Resident";
    }

    return "Unknown";
}

ImVec4 texture_state_color(omega::GpuTextureState state)
{
    switch (state)
    {
    case omega::GpuTextureState::NotResident:
        return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

    case omega::GpuTextureState::UploadPending:
        return ImVec4(0.95f, 0.75f, 0.35f, 1.0f);

    case omega::GpuTextureState::Uploading:
        return ImVec4(0.40f, 0.65f, 0.95f, 1.0f);

    case omega::GpuTextureState::Resident:
        return ImVec4(0.40f, 0.85f, 0.50f, 1.0f);
    }

    return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
}

void render_texture_state(omega::GpuTextureState state)
{
    ImGui::TextColored(texture_state_color(state), "%s", texture_state_name(state));
}

} // namespace

namespace omega_editor
{

TextureAssetsPanel::TextureAssetsPanel(const omega::TextureSystem& textures,
                                       const omega::GpuTextureSystem& gpu_textures)
    : m_textures(textures), m_gpu_textures(gpu_textures)
{
}

const char* TextureAssetsPanel::title() const
{
    return "Textures";
}

void TextureAssetsPanel::render()
{
    ImGui::PushID(this);

    if (m_selected_texture.is_valid() && !m_textures.get(m_selected_texture))
        m_selected_texture = {};

    render_overview();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    render_toolbar();

    ImGui::Spacing();

    switch (m_view_mode)
    {
    case ViewMode::List:
        render_list();
        break;

    case ViewMode::Grid:
        render_grid();
        break;
    }

    ImGui::PopID();
}

void TextureAssetsPanel::render_overview()
{
    uint32_t resident_count = 0;
    uint32_t pending_count = 0;
    uint32_t not_resident_count = 0;

    m_textures.for_each(
        [&](omega::TextureHandle handle, const omega::TextureData&)
        {
            switch (m_gpu_textures.get_state(handle))
            {
            case omega::GpuTextureState::Resident:
                ++resident_count;
                break;

            case omega::GpuTextureState::UploadPending:
            case omega::GpuTextureState::Uploading:
                ++pending_count;
                break;

            case omega::GpuTextureState::NotResident:
                ++not_resident_count;
                break;
            }
        });

    if (ImGui::BeginTable("TextureOverview", 4, ImGuiTableFlags_SizingStretchSame))
    {
        ImGui::TableNextColumn();

        ImGui::TextDisabled("Loaded Textures");
        ImGui::Text("%u", m_textures.texture_count());

        ImGui::TableNextColumn();

        ImGui::TextDisabled("Resident");
        ImGui::TextColored(ImVec4(0.40f, 0.85f, 0.50f, 1.0f), "%u", resident_count);

        ImGui::TableNextColumn();

        ImGui::TextDisabled("Pending");
        ImGui::Text("%u", pending_count);

        ImGui::TableNextColumn();

        ImGui::TextDisabled("Not Resident");
        ImGui::Text("%u", not_resident_count);

        ImGui::EndTable();
    }
}

void TextureAssetsPanel::render_toolbar()
{
    if (ImGui::RadioButton("List", m_view_mode == ViewMode::List))
        m_view_mode = ViewMode::List;

    ImGui::SameLine();

    if (ImGui::RadioButton("Grid", m_view_mode == ViewMode::Grid))
        m_view_mode = ViewMode::Grid;

    ImGui::SameLine();

    ImGui::Checkbox("Resident Only", &m_resident_only);

if (m_view_mode == ViewMode::Grid)
    {
        ImGui::SameLine();

        ImGui::SetNextItemWidth(120.0f);
        ImGui::SliderInt("Columns", &m_grid_columns, min_columns, max_columns, "%d", ImGuiSliderFlags_AlwaysClamp);

        ImGui::SetItemTooltip("Number of thumbnails per row");
    }

    const auto* selected = m_textures.get(m_selected_texture);
    if (selected && selected->asset.array_layers > 1)
    {
        ImGui::SameLine();

        const int max_layer = static_cast<int>(selected->asset.array_layers - 1);
        m_preview_layer = std::clamp(m_preview_layer, 0, max_layer);

        ImGui::SetNextItemWidth(140.0f);

        ImGui::SliderInt("Layer", &m_preview_layer, 0, max_layer);
    }
}

void TextureAssetsPanel::set_thumbnail_cache(TextureThumbnailCache& thumbnails)
{
    m_thumbnails = &thumbnails;
}

bool TextureAssetsPanel::is_visible(omega::TextureHandle handle) const
{
    return !m_resident_only || m_gpu_textures.is_resident(handle);
}

void TextureAssetsPanel::render_grid()
{
    if (!ImGui::BeginChild("TextureGrid"))
    {
        ImGui::EndChild();
        return;
    }

    constexpr float padding = 6.0f;

    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float text_height = ImGui::GetTextLineHeightWithSpacing();
    const float available_width = ImGui::GetContentRegionAvail().x;

    const int columns = std::clamp(m_grid_columns, min_columns, max_columns);
    const float card_width = std::max(1.0f, (available_width - spacing * (columns - 1)) / columns);
    const float thumbnail_size = std::max(1.0f, card_width - padding * 2.0f);
    const float card_height = thumbnail_size + padding * 2.0f + text_height * 3.0f;

    int index = 0;

    m_textures.for_each(
        [&](omega::TextureHandle handle, const omega::TextureData& data)
        {
            if (!is_visible(handle))
                return;

            if (index % columns != 0)
                ImGui::SameLine();

            ++index;

            ImGui::PushID(static_cast<int>(handle.index));
            ImGui::PushID(static_cast<int>(handle.generation));

            if (ImGui::InvisibleButton("##TextureCard", ImVec2(card_width, card_height)))
                m_selected_texture = handle;

            const bool hovered = ImGui::IsItemHovered();
            const bool selected = m_selected_texture == handle;

            if (ImGui::IsItemVisible())
            {
                const auto& asset = data.asset;
                const auto state = m_gpu_textures.get_state(handle);
                const uint32_t references = m_gpu_textures.reference_count(handle);

                ImDrawList* draw = ImGui::GetWindowDrawList();

                const ImVec2 min = ImGui::GetItemRectMin();
                const ImVec2 max = ImGui::GetItemRectMax();

                // Card background
                const ImGuiCol background = selected  ? ImGuiCol_HeaderActive
                                            : hovered ? ImGuiCol_HeaderHovered
                                                      : ImGuiCol_FrameBg;

                draw->AddRectFilled(min, max, ImGui::GetColorU32(background), 4.0f);

                if (selected)
                    draw->AddRect(min, max, ImGui::GetColorU32(ImGuiCol_CheckMark), 4.0f);

                // Thumbnail
                const ImVec2 preview_min(min.x + padding, min.y + padding);
                const ImVec2 preview_max(preview_min.x + thumbnail_size, preview_min.y + thumbnail_size);

                std::optional<ImTextureID> thumbnail;

                if (m_thumbnails)
                {
                    const uint32_t layer = m_selected_texture == handle ? static_cast<uint32_t>(m_preview_layer) : 0;
                    thumbnail = m_thumbnails->get_thumbnail(handle, layer);
                }

                const float aspect_ratio =
                    static_cast<float>(asset.width) / static_cast<float>(std::max(1u, asset.height));

                widgets::draw_asset_thumbnail(*draw, preview_min, preview_max, thumbnail, aspect_ratio);

                // Residency indicator
                const ImVec2 indicator(preview_max.x - 9.0f, preview_min.y + 9.0f);

                draw->AddCircleFilled(indicator, 6.0f, IM_COL32(25, 25, 25, 220));
                draw->AddCircleFilled(indicator, 3.5f, ImGui::GetColorU32(texture_state_color(state)));

                // Metadata
                char name[64];
                char dimensions[64];
                char residency[64];

                std::snprintf(name, sizeof(name), "Texture %u", handle.index);

                std::snprintf(dimensions, sizeof(dimensions), "%u x %u", asset.width, asset.height);

                std::snprintf(residency, sizeof(residency), "%u refs%s", references,
                              m_gpu_textures.is_manually_resident(handle) ? " | Pinned" : "");

                ImVec2 text_pos(preview_min.x, preview_max.y + padding);

                draw->PushClipRect(min, max, true);

                draw->AddText(text_pos, ImGui::GetColorU32(ImGuiCol_Text), name);

                text_pos.y += text_height;
                draw->AddText(text_pos, ImGui::GetColorU32(ImGuiCol_TextDisabled), dimensions);

                text_pos.y += text_height;
                draw->AddText(text_pos, ImGui::GetColorU32(texture_state_color(state)), residency);

                draw->PopClipRect();

                if (hovered)
                {
                    ImGui::BeginTooltip();

                    ImGui::TextUnformatted(name);
                    ImGui::Separator();

                    ImGui::Text("Dimensions: %u x %u x %u", asset.width, asset.height, asset.depth);

                    ImGui::Text("Mip Levels: %u", asset.mip_levels);
                    ImGui::Text("Array Layers: %u", asset.array_layers);

                    ImGui::Text("References: %u", references);

                    render_texture_state(state);

                    if (m_gpu_textures.is_manually_resident(handle))
                        ImGui::TextDisabled("Manually pinned");

                    ImGui::EndTooltip();
                }
            }

            ImGui::PopID();
            ImGui::PopID();
        });

    if (index == 0)
        ImGui::TextDisabled("No textures to display.");

    ImGui::EndChild();
}

void TextureAssetsPanel::render_list()
{
    constexpr ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                      ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                                      ImGuiTableFlags_SizingStretchProp;

    if (!ImGui::BeginTable("TextureAssets", 6, flags, ImVec2(0.0f, 0.0f)))
        return;

    ImGui::TableSetupColumn("Texture", ImGuiTableColumnFlags_WidthStretch, 1.5f);
    ImGui::TableSetupColumn("Dimensions", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableSetupColumn("Mips", ImGuiTableColumnFlags_WidthStretch, 0.5f);
    ImGui::TableSetupColumn("GPU State", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableSetupColumn("References", ImGuiTableColumnFlags_WidthStretch, 0.7f);
    ImGui::TableSetupColumn("Pinned", ImGuiTableColumnFlags_WidthStretch, 0.5f);

    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();

    m_textures.for_each(
        [&](omega::TextureHandle handle, const omega::TextureData& data)
        {
            if (!is_visible(handle))
                return;

            const omega::GpuTextureState state = m_gpu_textures.get_state(handle);
            if (m_resident_only && state != omega::GpuTextureState::Resident)
                return;

            const auto& asset = data.asset;

            ImGui::PushID(static_cast<int>(handle.index));
            ImGui::PushID(static_cast<int>(handle.generation));

            ImGui::TableNextRow();

            // Texture
            ImGui::TableSetColumnIndex(0);

            constexpr float preview_size = 32.0f;

            const ImVec2 preview_min = ImGui::GetCursorScreenPos();
            const ImVec2 preview_max{preview_min.x + preview_size, preview_min.y + preview_size};

            std::optional<ImTextureID> thumbnail;

            if (m_thumbnails && ImGui::IsRectVisible(ImVec2(preview_size, preview_size)))
            {
                const uint32_t layer = m_selected_texture == handle ? static_cast<uint32_t>(m_preview_layer) : 0;
                thumbnail = m_thumbnails->get_thumbnail(handle, layer);
            }

            const float aspect_ratio = static_cast<float>(asset.width) / static_cast<float>(std::max(1u, asset.height));

            if (ImGui::IsRectVisible(ImVec2(preview_size, preview_size)))
                widgets::draw_asset_thumbnail(*ImGui::GetWindowDrawList(), preview_min, preview_max, thumbnail, aspect_ratio);

            ImGui::Dummy(ImVec2(preview_size, preview_size));

            ImGui::SameLine();

            char name[64];
            std::snprintf(name, sizeof(name), "Texture %u", handle.index);

            if (ImGui::Selectable(name, m_selected_texture == handle, ImGuiSelectableFlags_None, ImVec2(0.0f, preview_size)))
                m_selected_texture = handle;

            // Dimensions
            ImGui::TableSetColumnIndex(1);

            if (asset.depth > 1)
                ImGui::Text("%u x %u x %u", asset.width, asset.height, asset.depth);
            else
                ImGui::Text("%u x %u", asset.width, asset.height);

            // Mip levels
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%u", asset.mip_levels);

            // GPU state
            ImGui::TableSetColumnIndex(3);
            render_texture_state(state);

            // Residency references
            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%u", m_gpu_textures.reference_count(handle));

            // Manual residency
            ImGui::TableSetColumnIndex(5);

            if (m_gpu_textures.is_manually_resident(handle))
                ImGui::Text("Yes");
            else
                ImGui::TextDisabled("No");

            ImGui::PopID();
            ImGui::PopID();
        });

    ImGui::EndTable();
}

} // namespace omega_editor