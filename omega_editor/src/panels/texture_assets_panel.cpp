#include <omega_editor/panels/texture_assets_panel.hpp>

#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/texture_drag_drop.hpp>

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

    render_overview();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    render_toolbar();

    ImGui::Spacing();

    const auto previous_selection = m_browser.selected();

    const auto items = collect_assets();

    m_browser.render(
        items,
        {"Dimensions", "Mips", "Layers", "GPU State", "References", "Pinned"},
        [this, previous_selection](const widgets::AssetBrowserKey& key)
        {
            const omega::TextureHandle handle{key.index, key.generation};

            const uint32_t layer = previous_selection && *previous_selection == key
                                   ? static_cast<uint32_t>(m_preview_layer)
                                   : 0u;

            return get_thumbnail(handle, layer);
        },
        [](const widgets::AssetBrowserKey& key)
        {
            widgets::begin_texture_drag(omega::TextureHandle{key.index, key.generation});
        });

    if (previous_selection != m_browser.selected())
        m_preview_layer = 0;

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
    m_browser.render_toolbar();

    ImGui::SameLine();
    ImGui::Checkbox("Resident Only", &m_resident_only);

    const auto& selected = m_browser.selected();

    if (!selected)
        return;

    const omega::TextureHandle handle{selected->index, selected->generation};

    const auto* data = m_textures.get(handle);
    if (!data || data->asset.array_layers <= 1)
        return;

    const int max_layer = static_cast<int>(data->asset.array_layers - 1);

    m_preview_layer = std::clamp(m_preview_layer, 0, max_layer);

    ImGui::SameLine();

    ImGui::SetNextItemWidth(140.0f);
    ImGui::SliderInt("Layer", &m_preview_layer, 0, max_layer);
}

void TextureAssetsPanel::set_thumbnail_cache(TextureThumbnailCache& thumbnails)
{
    m_thumbnails = &thumbnails;
}

bool TextureAssetsPanel::select(omega::TextureHandle handle)
{
    if (!m_textures.get(handle))
        return false;

    const auto key = widgets::asset_browser_key(handle);

    if (m_browser.selected() != key)
        m_preview_layer = 0;

    m_resident_only = false;

    m_browser.select(key);

    return true;
}

omega::TextureHandle TextureAssetsPanel::selected() const
{
    const auto& selection = m_browser.selected();
    if (!selection || selection->type != typeid(omega::TextureHandle))
        return {};

    const omega::TextureHandle handle{selection->index, selection->generation};

    return m_textures.get(handle) ? handle : omega::TextureHandle{};
}

std::optional<ImTextureID> TextureAssetsPanel::get_thumbnail(omega::TextureHandle handle, uint32_t array_layer)
{
    if (!m_thumbnails)
        return std::nullopt;

    return m_thumbnails->get_thumbnail(handle, array_layer);
}

std::vector<widgets::AssetBrowserItem> TextureAssetsPanel::collect_assets() const
{
    std::vector<widgets::AssetBrowserItem> items;

    items.reserve(m_textures.texture_count());

    m_textures.for_each(
        [&](omega::TextureHandle handle, const omega::TextureData& data)
        {
            const auto& asset = data.asset;
            const auto state = m_gpu_textures.get_state(handle);
            const auto references = m_gpu_textures.reference_count(handle);

            const bool pinned = m_gpu_textures.is_manually_resident(handle);

            std::string dimensions = std::to_string(asset.width) + " x " + std::to_string(asset.height);

            if (asset.depth > 1)
                dimensions += " x " + std::to_string(asset.depth);

            widgets::AssetBrowserItem item{};

            item.key = widgets::asset_browser_key(handle);

            item.name = "Texture " + std::to_string(handle.index);
            item.subtitle = dimensions;

            item.detail = std::to_string(references) + " refs";

            if (pinned)
                item.detail += " | Pinned";

            item.status_color = texture_state_color(state);

            item.preview_aspect = static_cast<float>(asset.width) / static_cast<float>(std::max(1u, asset.height));

            item.visible = is_visible(handle);

            item.cells = {{dimensions},
                          {std::to_string(asset.mip_levels)},
                          {std::to_string(asset.array_layers)},
                          {texture_state_name(state), texture_state_color(state)},
                          {std::to_string(references)},
                          {pinned ? "Yes" : "No"}};

            items.push_back(std::move(item));
        });

    return items;
}

bool TextureAssetsPanel::is_visible(omega::TextureHandle handle) const
{
    return !m_resident_only || m_gpu_textures.is_resident(handle);
}

} // namespace omega_editor