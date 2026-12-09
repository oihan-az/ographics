#include <omega_editor/panels/texture_assets_panel.hpp>
#include <omega_editor/panels/texture_inspection_panel.hpp>

#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <omega/texture/gpu_texture_system.hpp>
#include <omega/texture/texture_system.hpp>

#include <algorithm>

namespace omega_editor
{

TextureInspectionPanel::TextureInspectionPanel(const omega::TextureSystem& textures,
                                               const omega::GpuTextureSystem& gpu_textures, TextureAssetsPanel& assets)
    : m_textures(textures), m_gpu_textures(gpu_textures), m_assets(assets)
{
}

const char* TextureInspectionPanel::title() const
{
    return "Texture Inspector";
}

void TextureInspectionPanel::render()
{
    const omega::TextureHandle handle = m_assets.selected();

    const auto* texture = m_textures.get(handle);

    if (!texture)
    {
        ImGui::TextDisabled("No texture selected.");
        return;
    }

    if (handle != m_last_selected)
    {
        m_last_selected = handle;
        m_preview_layer = 0;
    }

    const auto& asset = texture->asset;

    ImGui::PushID(this);

    ImGui::Text("Texture %u", handle.index);

    ImGui::SeparatorText("Preview");

    if (asset.array_layers > 1)
    {
        const int max_layer = static_cast<int>(asset.array_layers - 1);

        m_preview_layer = std::clamp(m_preview_layer, 0, max_layer);

        ImGui::SliderInt("Layer", &m_preview_layer, 0, max_layer);
    }
    else
    {
        m_preview_layer = 0;
    }

    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);

    const float aspect = static_cast<float>(asset.width) / static_cast<float>(std::max(1u, asset.height));

    const ImVec2 min = ImGui::GetCursorScreenPos();
    const ImVec2 max(min.x + width, min.y + width);

    if (ImGui::IsRectVisible(min, max))
    {
        widgets::draw_asset_thumbnail(*ImGui::GetWindowDrawList(), min, max,
                                      m_assets.get_thumbnail(handle, static_cast<uint32_t>(m_preview_layer)), aspect);
    }

    ImGui::Dummy(ImVec2(width, width));

    ImGui::SeparatorText("Properties");

    if (widgets::begin_properties("TextureProperties"))
    {
        widgets::property("Width");
        ImGui::Text("%u", asset.width);

        widgets::property("Height");
        ImGui::Text("%u", asset.height);

        widgets::property("Depth");
        ImGui::Text("%u", asset.depth);

        widgets::property("Mip Levels");
        ImGui::Text("%u", asset.mip_levels);

        widgets::property("Array Layers");
        ImGui::Text("%u", asset.array_layers);

        ogfx::FormatInfo format_info{};

        if (ogfx::get_format_info(asset.format, format_info))
        {
            widgets::property("Bytes per Texel");
            ImGui::Text("%u", format_info.bytes_per_pixel);
        }

        widgets::property("Index");
        ImGui::Text("%u", handle.index);

        widgets::property("Generation");
        ImGui::Text("%u", handle.generation);

        ImGui::EndTable();
    }

    ImGui::SeparatorText("GPU Resources");

    if (widgets::begin_properties("TextureGpuProperties"))
    {
        widgets::property("Resident");
        ImGui::TextUnformatted(m_gpu_textures.is_resident(handle) ? "Yes" : "No");

        widgets::property("References");
        ImGui::Text("%u", m_gpu_textures.reference_count(handle));

        widgets::property("Pinned");
        ImGui::TextUnformatted(m_gpu_textures.is_manually_resident(handle) ? "Yes" : "No");

        ImGui::EndTable();
    }

    ImGui::PopID();
}

} // namespace omega_editor