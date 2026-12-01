#include <omega_editor/render_feature_editor/editors/shadow_map_gen_editor.hpp>

#include <omega/graphics/pipelines/raster_pipeline/features/shadow_map_gen.hpp>

#include <omega/core/component/component_system.hpp>
#include <omega/shadows/directional_shadow.hpp>
#include <omega/shadows/point_shadow.hpp>
#include <omega/shadows/spot_shadow.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace
{

struct DebugShadowTile
{
    omega::ShadowMapType type;
    omega::Entity light;
    uint32_t view_index;
    uint32_t x;
    uint32_t y;
    uint32_t size;
};

struct DebugAtlasPage
{
    uint32_t index;
    uint32_t generation;
    uint32_t resolution;

    uint64_t used_pixels = 0;
    std::vector<DebugShadowTile> tiles;
};

ImU32 shadow_tile_color(omega::ShadowMapType type)
{
    switch (type)
    {
    case omega::ShadowMapType::Directional:
        return IM_COL32(80, 126, 186, 230);

    case omega::ShadowMapType::Spot:
        return IM_COL32(90, 163, 135, 230);

    case omega::ShadowMapType::Point:
        return IM_COL32(214, 164, 94, 230);
    }

    return IM_COL32(150, 150, 150, 230);
}

const char* shadow_type_name(omega::ShadowMapType type)
{
    switch (type)
    {
    case omega::ShadowMapType::Directional:
        return "Directional";

    case omega::ShadowMapType::Spot:
        return "Spot";

    case omega::ShadowMapType::Point:
        return "Point";
    }

    return "Unknown";
}

} // namespace

namespace omega_editor
{

void edit_shadow_map_gen(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    // Build live page information
    std::vector<DebugAtlasPage> pages;

    for (const auto& page : shadows.atlas_pages())
    {
        pages.push_back({page.handle.index, page.handle.generation, page.resolution});
    }

    std::sort(pages.begin(), pages.end(), [](const auto& a, const auto& b) { return a.index < b.index; });

    // Gather all current shadow-view placements
    auto collect = [&](omega::ShadowMapType type, const auto& entities)
    {
        for (omega::Entity entity : entities)
        {
            const uint32_t count = shadows.view_count(type, entity);
            for (uint32_t i = 0; i < count; ++i)
            {
                const auto view = shadows.shadow_view(type, entity, i);
                if (!view)
                    continue;

                const auto& handle = view->placement.handle.page;
                const auto& tile = view->placement.tile;

                auto it = std::find_if(pages.begin(), pages.end(), [&](const DebugAtlasPage& page)
                                       { return page.index == handle.index && page.generation == handle.generation; });

                if (it == pages.end())
                    continue;

                it->tiles.push_back({type, entity, i, tile.x, tile.y, tile.size});
                it->used_pixels += uint64_t(tile.size) * uint64_t(tile.size);
            }
        }
    };

    collect(omega::ShadowMapType::Directional, components.entities_with<omega::DirectionalShadow>());
    collect(omega::ShadowMapType::Spot, components.entities_with<omega::SpotShadow>());
    collect(omega::ShadowMapType::Point, components.entities_with<omega::PointShadow>());

    const uint32_t max_pages = shadows.atlas_settings().max_atlases;
    const uint32_t page_budget = shadows.page_budget(); 
    const uint32_t allocated_pages = static_cast<uint32_t>(pages.size()); 
    const uint32_t available_page_slots = page_budget > allocated_pages ? page_budget - allocated_pages : 0;
    
    uint64_t total_pixels = 0;
    uint64_t used_pixels = 0;
    size_t tile_count = 0;
    for (const auto& page : pages)
    {
        total_pixels += uint64_t(page.resolution) * page.resolution;
        used_pixels += page.used_pixels;
        tile_count += page.tiles.size();
    }
    
    const uint64_t free_pixels = total_pixels - used_pixels; 
    const float occupancy = total_pixels > 0 ? float(double(used_pixels) / double(total_pixels)) : 0.0f;
    
    ImGui::TextUnformatted("Capacity & Usage");
    ImGui::Separator();
    
    ImGui::Text("Allocated pages: %u / %u", allocated_pages, page_budget);
    ImGui::Text("Maximum pages:   %u", max_pages);
    ImGui::Text("Available slots: %u", available_page_slots);
    ImGui::Text("Allocated tiles: %zu", tile_count);
    
    ImGui::Spacing();
    
    ImGui::Text("Used space: %.2f Mpixels", double(used_pixels) / 1000000.0);
    ImGui::Text("Free space: %.2f Mpixels", double(free_pixels) / 1000000.0);
    
    ImGui::ProgressBar(std::clamp(occupancy, 0.0f, 1.0f), ImVec2(-1.0f, 0.0f));
    
    ImGui::TextDisabled("%.1f%% used | %.1f%% free", occupancy * 100.0f, (1.0f - occupancy) * 100.0f);
    
    ImGui::Spacing();
    ImGui::Separator();
    
    ImGui::TextUnformatted("Atlas Settings");
    ImGui::Spacing();
    
    int budget = static_cast<int>(shadows.page_budget());
    
    if (ImGui::SliderInt("Page budget", &budget, 1, static_cast<int>(max_pages)))
    {
        shadows.set_page_budget(static_cast<uint32_t>(budget));
    }
    
    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip("Maximum number of physical atlas pages the allocator "
                          "may create. Cannot be reduced below pages currently in use.");
    }
    
    ImGui::TextDisabled("Descriptor capacity: %u pages", max_pages);
    
    ImGui::Spacing();
    ImGui::Separator();
    
    ImGui::Separator();
    
    for (const auto& page : pages)
    {
        ImGui::PushID(static_cast<int>(page.index));
    
        const uint64_t capacity = uint64_t(page.resolution) * page.resolution;
        const float usage = capacity > 0 ? float(double(page.used_pixels) / double(capacity)) : 0.0f;
    
        ImGui::Text("Page %u  |  %u x %u  |  Generation %u", page.index, page.resolution, page.resolution, page.generation);
        ImGui::Text("%zu tiles  |  %.1f%% used  |  %.1f%% free", page.tiles.size(), usage * 100.0f, std::max(0.0f, 100.0f - usage * 100.0f));
    
        ImGui::ProgressBar(std::clamp(usage, 0.0f, 1.0f), ImVec2(-1.0f, 0.0f));
    
        // Draw the atlas as a square with colored tile allocations
        const float preview_size = std::min(340.0f, ImGui::GetContentRegionAvail().x);
        if (preview_size <= 0.0f)
        {
            ImGui::PopID();
            continue;
        }
    
        const ImVec2 origin = ImGui::GetCursorScreenPos();
    
        ImGui::InvisibleButton("##AtlasPreview", ImVec2(preview_size, preview_size));
    
        ImDrawList* draw = ImGui::GetWindowDrawList();
    
        draw->AddRectFilled(origin, ImVec2(origin.x + preview_size, origin.y + preview_size), IM_COL32(37, 43, 52, 255));
    
        const DebugShadowTile* hovered_tile = nullptr;
        const float scale = page.resolution > 0 ? preview_size / float(page.resolution) : 0.0f;
        for (const auto& tile : page.tiles)
        {
            const ImVec2 min{origin.x + float(tile.x) * scale, origin.y + float(tile.y) * scale};
            const ImVec2 max{min.x + float(tile.size) * scale, min.y + float(tile.size) * scale};
    
            draw->AddRectFilled(min, max, shadow_tile_color(tile.type));
            draw->AddRect(min, max, IM_COL32(18, 22, 28, 255));
    
            if (ImGui::IsItemHovered() && ImGui::IsMouseHoveringRect(min, max))
            {
                hovered_tile = &tile;
            }
        }
    
        draw->AddRect(origin, ImVec2(origin.x + preview_size, origin.y + preview_size), ImGui::GetColorU32(ImGuiCol_Border));
    
        if (hovered_tile)
        {
            ImGui::BeginTooltip();
    
            ImGui::Text("%s shadow", shadow_type_name(hovered_tile->type));
            ImGui::Text("Entity: %u", hovered_tile->light.index);
            ImGui::Text("Cascade / face: %u", hovered_tile->view_index);
            ImGui::Text("Tile: (%u, %u), %u x %u", hovered_tile->x, hovered_tile->y, hovered_tile->size, hovered_tile->size);
    
            ImGui::EndTooltip();
        }
    
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::PopID();
    }
    
    if (pages.empty())
        ImGui::TextDisabled("No shadow atlas pages allocated.");
}

} // namespace omega_editor