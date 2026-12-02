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
#include <string>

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

struct DebugShadowLodEntry
{
    omega::ShadowMapType type;
    omega::Entity light;

    float projected_extent = 0.0f;

    uint32_t desired_resolution = 0;
    uint32_t allocated_resolution = 0;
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

bool edit_shadow_lod(omega::ShadowMapGen& shadows)
{
    if (!ImGui::CollapsingHeader("Shadow LOD", ImGuiTreeNodeFlags_DefaultOpen))
    {
        return false;
    }

    auto settings = shadows.lod_settings();

    bool changed = false;
    changed |= ImGui::Checkbox("Adaptive Resolution", &settings.enabled);

    ImGui::BeginDisabled(!settings.enabled);

    const auto& atlas = shadows.atlas_settings();
    if (ImGui::BeginCombo("Minimum Resolution", std::to_string(settings.min_resolution).c_str()))
    {
        for (uint32_t resolution = atlas.min_tile_resolution; resolution <= atlas.max_tile_resolution;)
        {
            const bool selected = resolution == settings.min_resolution;
            if (ImGui::Selectable(std::to_string(resolution).c_str(), selected))
            {
                settings.min_resolution = resolution;
                changed = true;
            }

            if (selected)
                ImGui::SetItemDefaultFocus();

            if (resolution >= atlas.max_tile_resolution || resolution > atlas.max_tile_resolution / 2)
                break;

            resolution *= 2;
        }

        ImGui::EndCombo();
    }

    changed |= ImGui::SliderFloat("Resolution Scale", &settings.resolution_scale, 0.1f, 2.0f, "%.2f");

    ImGui::SetItemTooltip("Shadow resolution demand relative to the projected screen-space size of the light.");

    changed |= ImGui::SliderFloat("Upgrade Threshold", &settings.upgrade_threshold, 1.0f, 1.5f, "%.2f");
    changed |= ImGui::SliderFloat("Downgrade Threshold", &settings.downgrade_threshold, 0.25f, 1.0f, "%.2f");

    int delay = static_cast<int>(settings.downgrade_delay_frames);

    if (ImGui::SliderInt("Downgrade Delay", &delay, 0, 120, "%d frames"))
    {
        settings.downgrade_delay_frames = static_cast<uint32_t>(delay);
        changed = true;
    }

    ImGui::Spacing();
    ImGui::Separator();

    ImGui::TextUnformatted("Shadow Culling");

    changed |= ImGui::Checkbox("Enable Culling", &settings.culling_enabled);

    ImGui::BeginDisabled(!settings.culling_enabled);

    changed |= ImGui::DragFloat("Cull Threshold", &settings.cull_threshold, 1.0f, 0.0f, 128.0f, "%.0f px");

    ImGui::SetItemTooltip("Remove shadow maps when the projected light "
                          "extent falls below this threshold.");

    changed |= ImGui::DragFloat("Restore Threshold", &settings.restore_threshold, 1.0f, settings.cull_threshold, 256.0f,
                                "%.0f px");

    ImGui::SetItemTooltip("Restore culled shadow maps when the projected "
                          "light extent exceeds this threshold.");

    if (settings.restore_threshold < settings.cull_threshold)
    {
        settings.restore_threshold = settings.cull_threshold;
        changed = true;
    }

    int cull_delay = static_cast<int>(settings.cull_delay_frames);

    if (ImGui::SliderInt("Cull Delay", &cull_delay, 0, 120, "%d frames"))
    {
        settings.cull_delay_frames = static_cast<uint32_t>(cull_delay);

        changed = true;
    }

    ImGui::EndDisabled();

    ImGui::EndDisabled();

    if (changed)
        shadows.set_lod_settings(settings);

    return true;
}

void render_shadow_lod_statistics(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    uint32_t active_count = 0;

    std::vector<DebugShadowLodEntry> pending;
    std::vector<DebugShadowLodEntry> culled;

    const auto collect = [&](omega::ShadowMapType type, const auto& entities)
    {
        for (omega::Entity light : entities)
        {
            const auto* lod = shadows.lod_state(type, light);

            if (!lod || !lod->initialized)
                continue;

            DebugShadowLodEntry entry{};
            entry.type = type;
            entry.light = light;
            entry.projected_extent = lod->projected_extent;
            entry.desired_resolution = lod->desired_resolution;

            const auto view = shadows.shadow_view(type, light);
            if (view)
                entry.allocated_resolution = view->resolution;

            if (shadows.is_pending(type, light))
            {
                pending.push_back(entry);
            }
            else if (lod->desired_resolution == 0 && !view)
            {
                culled.push_back(entry);
            }
            else if (view)
            {
                ++active_count;
            }
        }
    };

    collect(omega::ShadowMapType::Spot, components.entities_with<omega::SpotShadow>());
    collect(omega::ShadowMapType::Point, components.entities_with<omega::PointShadow>());

    const auto sort_entries = [](auto& entries)
    {
        std::sort(entries.begin(), entries.end(),
                  [](const auto& a, const auto& b)
                  {
                      if (a.type != b.type)
                          return a.type < b.type;

                      return a.light.index < b.light.index;
                  });
    };

    sort_entries(pending);
    sort_entries(culled);

    if (!ImGui::CollapsingHeader("Statistics", ImGuiTreeNodeFlags_DefaultOpen))
    {
        return;
    }

    ImGui::TextColored(ImVec4(0.45f, 0.75f, 0.55f, 1.0f), "Active: %u", active_count);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.90f, 0.65f, 0.35f, 1.0f), "Pending: %zu", pending.size());
    ImGui::SameLine();
    ImGui::TextDisabled("Culled: %zu", culled.size());

    ImGui::Spacing();

    // Pending allocations
    const std::string pending_label = "Pending Allocations (" + std::to_string(pending.size()) + ")###PendingAllocations";
    if (ImGui::TreeNode(pending_label.c_str()))
    {
        if (pending.empty())
        {
            ImGui::TextDisabled("No pending allocations.");
        }
        else
        {
            constexpr ImGuiTableFlags flags =
                ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp;

            if (ImGui::BeginTable("PendingLights", 4, flags))
            {
                ImGui::TableSetupColumn("Light");
                ImGui::TableSetupColumn("Extent");
                ImGui::TableSetupColumn("Desired");
                ImGui::TableSetupColumn("Allocated");

                ImGui::TableHeadersRow();

                for (const auto& entry : pending)
                {
                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%s #%u", shadow_type_name(entry.type), entry.light.index);

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%.1f px", entry.projected_extent);

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%u", entry.desired_resolution);

                    ImGui::TableSetColumnIndex(3);

                    if (entry.allocated_resolution != 0)
                    {
                        ImGui::Text("%u", entry.allocated_resolution);
                    }
                    else
                    {
                        ImGui::TextDisabled("None");
                    }
                }

                ImGui::EndTable();
            }
        }

        ImGui::TreePop();
    }

    // Culled shadows
    const std::string culled_label = "Culled Shadows (" + std::to_string(culled.size()) + ")###CulledShadows";
    if (ImGui::TreeNode(culled_label.c_str()))
    {
        if (culled.empty())
        {
            ImGui::TextDisabled("No culled shadows.");
        }
        else
        {
            constexpr ImGuiTableFlags flags =
                ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp;

            if (ImGui::BeginTable("CulledLights", 3, flags))
            {
                ImGui::TableSetupColumn("Light");
                ImGui::TableSetupColumn("Extent");
                ImGui::TableSetupColumn("Reason");

                ImGui::TableHeadersRow();

                for (const auto& entry : culled)
                {
                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%s #%u", shadow_type_name(entry.type), entry.light.index);

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%.1f px", entry.projected_extent);

                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextUnformatted(entry.projected_extent <= 0.0f ? "Off-screen" : "Small extent");
                }

                ImGui::EndTable();
            }
        }

        ImGui::TreePop();
    }
}

} // namespace

namespace omega_editor
{

void edit_shadow_map_gen(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    bool shadow_lod_open = edit_shadow_lod(shadows);

    ImGui::Spacing();

    if (shadow_lod_open)
    {
        render_shadow_lod_statistics(shadows, components);

        ImGui::Spacing();
    }

    if (!ImGui::CollapsingHeader("Atlas", ImGuiTreeNodeFlags_DefaultOpen))
    {
        return;
    }

    const uint32_t max_pages = shadows.atlas_settings().max_atlases;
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

    if (!ImGui::CollapsingHeader("Capacity & Usage", ImGuiTreeNodeFlags_DefaultOpen))
    {
        return;
    }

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
            ImGui::Text("Allocated resolution: %u", hovered_tile->size);
            if (shadows.is_pending(hovered_tile->type, hovered_tile->light))
                ImGui::TextColored(ImVec4(0.90f, 0.65f, 0.35f, 1.0f), "Allocation pending");

            if (const auto* lod = shadows.lod_state(hovered_tile->type, hovered_tile->light))
            {
                ImGui::Separator();

                const auto& settings = shadows.lod_settings();

                ImGui::Text("Screen extent: %.1f px", lod->projected_extent);
                ImGui::Text("Resolution demand: %.1f px", lod->projected_extent * settings.resolution_scale);
                ImGui::Text("Desired resolution: %u", lod->desired_resolution);
                ImGui::Text("Downgrade frames: %u / %u", lod->downgrade_frames, settings.downgrade_delay_frames);
                ImGui::Text("Cull frames: %u / %u", lod->cull_frames, settings.cull_delay_frames);
            }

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