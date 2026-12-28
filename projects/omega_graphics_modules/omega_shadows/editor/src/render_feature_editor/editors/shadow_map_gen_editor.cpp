#include <omega_shadows_editor/render_feature_editor/editors/shadow_map_gen_editor.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_shadows/features/shadows/shadow_map_gen.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>

#include <omega_editor/icons/icons.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/plot.hpp>
#include <omega_editor/widgets/split_bar.hpp>
#include <omega_editor/widgets/integer_editor.hpp>
#include <omega_editor/widgets/range_editor.hpp>
#include <omega_editor/widgets/resolution_editor.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>
#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/ui/visualization_colors.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace
{

using namespace omega_editor::widgets;

constexpr ImVec4 directional_color = omega_editor::visualization_colors::blue;
constexpr ImVec4 spot_color = omega_editor::visualization_colors::teal;
constexpr ImVec4 point_color = omega_editor::visualization_colors::violet;

constexpr ImVec4 resolution_demand_color = omega_editor::visualization_colors::blue;
constexpr ImVec4 reference_color = omega_editor::visualization_colors::neutral;

constexpr ImVec4 culling_color = omega_editor::visualization_colors::neutral;
constexpr ImVec4 hysteresis_color = omega_editor::visualization_colors::violet;
constexpr ImVec4 restoration_color = omega_editor::visualization_colors::teal;

constexpr ImVec4 atlas_occupancy_color = omega_editor::visualization_colors::cyan;

// Common shadow presentation
constexpr double pixels_per_megapixel = 1000000.0;
constexpr ImGuiTableFlags statistics_table_flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                                   ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings;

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

ImU32 shadow_tile_color(omega::ShadowMapType type)
{
    switch (type)
    {
    case omega::ShadowMapType::Directional:
        return omega_editor::visualization_colors::u32(directional_color);

    case omega::ShadowMapType::Spot:
        return omega_editor::visualization_colors::u32(spot_color);

    case omega::ShadowMapType::Point:
        return omega_editor::visualization_colors::u32(point_color);
    }

    return omega_editor::visualization_colors::u32(omega_editor::visualization_colors::neutral);
}

// Shadow LOD settings and previews
bool edit_frame_delay(const char* id, uint32_t& value)
{
    int delay = static_cast<int>(value);
    if (!ImGui::SliderInt(id, &delay, 0, 120, "%d frames", ImGuiSliderFlags_AlwaysClamp))
        return false;

    value = static_cast<uint32_t>(delay);
    return true;
}

void render_resolution_demand(float resolution_scale, uint32_t max_resolution)
{
    if (max_resolution == 0)
        return;

    ImGui::TextUnformatted("Resolution Demand");
    const PlotArea plot = begin_plot("##ResolutionDemand", 140.0f);
    const float max_extent = static_cast<float>(max_resolution);
    const float max_demand = std::max(max_extent, max_extent * resolution_scale);

    const auto evaluate = [&](float t)
    {
        return t * max_extent * resolution_scale / max_demand;
    };

    // Reference scale of one; this is continuous demand, not an allocation prediction
    plot.draw->AddLine(plot.point(0.0f, 0.0f), plot.point(1.0f, max_extent / max_demand),
                       omega_editor::visualization_colors::u32(reference_color, 0.5f));
    draw_plot_curve(plot, evaluate, omega_editor::visualization_colors::u32(resolution_demand_color));
    draw_plot_axes(plot, 0.0f, max_extent, 0.0f, max_demand);

    if (plot.hovered)
    {
        const float fraction = plot.mouse_fraction();
        const float extent = fraction * max_extent;
        draw_plot_cursor(plot, fraction, evaluate(fraction),
                         omega_editor::visualization_colors::u32(resolution_demand_color));
        ImGui::BeginTooltip();
        ImGui::Text("Projected extent: %.1f px", extent);
        ImGui::Text("Resolution demand: %.1f px", extent * resolution_scale);
        ImGui::TextDisabled("Before quantization and allocation.");
        ImGui::EndTooltip();
    }

    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("Projected extent / continuous resolution demand");
    ImGui::TextDisabled("Demand = extent * scale");
    ImGui::PopTextWrapPos();
}

void render_culling_thresholds(float cull, float restore)
{
    ImGui::TextUnformatted("Culling Thresholds");
    const PlotArea plot = begin_plot("##CullingThresholds", 58.0f, false);
    const float max_extent = std::max(256.0f, restore);
    const float cull_fraction = std::clamp(cull / max_extent, 0.0f, 1.0f);
    const float restore_fraction = std::clamp(restore / max_extent, cull_fraction, 1.0f);

    // The middle region retains the previous state; frame delays are not modeled here
    plot.draw->PushClipRect(plot.min, plot.max, true);
    plot.draw->AddRectFilled(plot.point(0.0f, 1.0f), plot.point(cull_fraction, 0.0f),
                             omega_editor::visualization_colors::u32(culling_color, 0.25f));
    plot.draw->AddRectFilled(plot.point(cull_fraction, 1.0f), plot.point(restore_fraction, 0.0f),
                             omega_editor::visualization_colors::u32(hysteresis_color, 0.75f));
    plot.draw->AddRectFilled(plot.point(restore_fraction, 1.0f), plot.point(1.0f, 0.0f),
                             omega_editor::visualization_colors::u32(restoration_color, 0.75f));
    plot.draw->PopClipRect();
    plot.draw->AddRect(plot.min, plot.max, ImGui::GetColorU32(ImGuiCol_Border), 3.0f);
    draw_plot_axes(plot, 0.0f, max_extent, 0.0f, 1.0f, false);

    if (plot.hovered)
    {
        const float extent = plot.mouse_fraction() * max_extent;
        ImGui::BeginTooltip();
        ImGui::Text("Projected extent: %.1f px", extent);
        ImGui::TextUnformatted(extent < cull      ? "Cull region"
                               : extent > restore ? "Restore region"
                                                  : "Hysteresis region");
        ImGui::Text("Cull / restore: %.1f / %.1f px", cull, restore);
        ImGui::TextDisabled("Threshold preview; ignores frame delays.");
        ImGui::EndTooltip();
    }

    ImGui::TextColored(culling_color, "Cull");

    ImGui::SameLine();

    ImGui::TextColored(hysteresis_color, "Hysteresis");

    ImGui::SameLine();

    ImGui::TextColored(restoration_color, "Restore");
}

// Live LOD allocation statistics
struct DebugShadowLodEntry
{
    omega::ShadowMapType type;
    omega::Entity light;
    float projected_extent = 0.0f;
    uint32_t desired_resolution = 0;
    uint32_t allocated_resolution = 0;
};

struct ShadowLodStatistics
{
    uint32_t active_count = 0;
    std::vector<DebugShadowLodEntry> pending;
    std::vector<DebugShadowLodEntry> culled;
};

ShadowLodStatistics collect_lod_statistics(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    ShadowLodStatistics result{};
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

            // Preserve pending precedence, even when an older allocation exists
            if (shadows.is_pending(type, light))
                result.pending.push_back(entry);
            else if (lod->desired_resolution == 0 && !view)
                result.culled.push_back(entry);
            else if (view)
                ++result.active_count;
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

    sort_entries(result.pending);
    sort_entries(result.culled);
    return result;
}

void render_pending_allocations(const std::vector<DebugShadowLodEntry>& entries)
{
    const std::string label = "Pending Allocations (" + std::to_string(entries.size()) + ")###PendingAllocations";
    if (!ImGui::TreeNodeEx(label.c_str(), section_flags))
        return;

    if (entries.empty())
    {
        ImGui::TextDisabled("No pending allocations.");
    }
    else if (ImGui::BeginTable("PendingLights", 4, statistics_table_flags))
    {
        ImGui::TableSetupColumn("Light");
        ImGui::TableSetupColumn("Extent");
        ImGui::TableSetupColumn("Desired");
        ImGui::TableSetupColumn("Allocated");
        ImGui::TableHeadersRow();

        for (const auto& entry : entries)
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
                ImGui::Text("%u", entry.allocated_resolution);
            else
                ImGui::TextDisabled("None");
        }

        ImGui::EndTable();
    }

    ImGui::TreePop();
}

void render_culled_shadows(const std::vector<DebugShadowLodEntry>& entries)
{
    const std::string label = "Culled Shadows (" + std::to_string(entries.size()) + ")###CulledShadows";
    if (!ImGui::TreeNodeEx(label.c_str(), section_flags))
        return;

    if (entries.empty())
    {
        ImGui::TextDisabled("No culled shadows.");
    }
    else if (ImGui::BeginTable("CulledLights", 3, statistics_table_flags))
    {
        ImGui::TableSetupColumn("Light");
        ImGui::TableSetupColumn("Extent");
        ImGui::TableSetupColumn("Reason");
        ImGui::TableHeadersRow();

        for (const auto& entry : entries)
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

    ImGui::TreePop();
}

void render_shadow_lod_statistics(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    if (!ImGui::TreeNodeEx("Statistics", section_flags))
        return;

    const ShadowLodStatistics stats = collect_lod_statistics(shadows, components);
    if (begin_overview("LodOverview", 3))
    {
        overview_column(0, "Active");
        ImGui::TextColored(omega_editor::semantic_colors::success, "%u", stats.active_count);
        overview_column(1, "Pending");
        ImGui::TextColored(omega_editor::semantic_colors::pending, "%zu", stats.pending.size());
        overview_column(2, "Culled");
        ImGui::TextDisabled("%zu", stats.culled.size());
        ImGui::EndTable();
    }

    ImGui::TextDisabled("Initialized point and spot shadow LOD states.");
    ImGui::Spacing();
    render_pending_allocations(stats.pending);
    render_culled_shadows(stats.culled);
    ImGui::TreePop();
}

bool edit_shadow_lod(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    if (!ImGui::TreeNodeEx("Shadow LOD", section_flags))
        return false;

    auto settings = shadows.lod_settings();
    const auto& atlas = shadows.atlas_settings();
    bool changed = false;

    ImGui::SeparatorText("Adaptive Resolution");
    if (begin_properties("LodEnabled"))
    {
        property("Enabled");
        changed |= ImGui::Checkbox("##AdaptiveResolution", &settings.enabled);
        ImGui::EndTable();
    }

    ImGui::BeginDisabled(!settings.enabled);
    if (begin_properties("ResolutionProperties"))
    {
        property("Minimum Resolution");
        changed |= edit_resolution("##MinimumResolution", settings.min_resolution, atlas.min_tile_resolution,
                                   atlas.max_tile_resolution);

        property("Resolution Scale");
        changed |= ImGui::SliderFloat("##ResolutionScale", &settings.resolution_scale, 0.1f, 2.0f, "%.2f");
        ImGui::SetItemTooltip("Shadow resolution demand relative to the projected screen-space size of the light.");
        ImGui::EndTable();
    }

    render_resolution_demand(settings.resolution_scale, atlas.max_tile_resolution);
    ImGui::Spacing();
    ImGui::SeparatorText("Resolution Hysteresis");
    if (begin_properties("ResolutionHysteresis"))
    {
        property("Upgrade Threshold");
        changed |= ImGui::SliderFloat("##UpgradeThreshold", &settings.upgrade_threshold, 1.0f, 1.5f, "%.2f");

        property("Downgrade Threshold");
        changed |= ImGui::SliderFloat("##DowngradeThreshold", &settings.downgrade_threshold, 0.25f, 1.0f, "%.2f");

        property("Downgrade Delay");
        changed |= edit_frame_delay("##DowngradeDelay", settings.downgrade_delay_frames);
        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::SeparatorText("Shadow Culling");
    if (begin_properties("CullingEnabled"))
    {
        property("Enabled");
        changed |= ImGui::Checkbox("##CullingEnabled", &settings.culling_enabled);
        ImGui::EndTable();
    }

    ImGui::BeginDisabled(!settings.culling_enabled);
    if (begin_properties("CullingProperties"))
    {
        property("Thresholds");

        RangeEditorOptions thresholds{};

        thresholds.minimum = 0.0f;
        thresholds.maximum = 256.0f;

        // Preserve the original cull threshold upper bound
        thresholds.first_maximum = 128.0f;

        thresholds.first_label = "Cull";
        thresholds.second_label = "Restore";

        thresholds.first_speed = 1.0f;
        thresholds.second_speed = 1.0f;

        thresholds.first_format = "%.0f px";
        thresholds.second_format = "%.0f px";

        thresholds.show_track = true;

        changed |= edit_range("##CullingThresholds", settings.cull_threshold, settings.restore_threshold, thresholds);

        ImGui::SetItemTooltip("Projected light extent thresholds.\n"
                              "Below Cull: remove shadow maps.\n"
                              "Above Restore: restore shadow maps.\n"
                              "Between both: retain the previous state.");

        property("Cull Delay");
        changed |= edit_frame_delay("##CullDelay", settings.cull_delay_frames);
        ImGui::EndTable();
    }

    // Keep the original threshold invariant
    if (settings.restore_threshold < settings.cull_threshold)
    {
        settings.restore_threshold = settings.cull_threshold;
        changed = true;
    }

    render_culling_thresholds(settings.cull_threshold, settings.restore_threshold);
    ImGui::EndDisabled();
    ImGui::EndDisabled();

    if (changed)
        shadows.set_lod_settings(settings);

    ImGui::Spacing();
    render_shadow_lod_statistics(shadows, components);
    ImGui::TreePop();
    return changed;
}

// Shadow atlas snapshot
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

    uint64_t capacity() const { return uint64_t(resolution) * resolution; }
};

struct AtlasStatistics
{
    uint64_t total_pixels = 0;
    uint64_t used_pixels = 0;
    size_t tile_count = 0;
};

std::vector<DebugAtlasPage> collect_atlas_pages(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    std::vector<DebugAtlasPage> pages;
    for (const auto& page : shadows.atlas_pages())
        pages.push_back({page.handle.index, page.handle.generation, page.resolution, 0, {}});

    std::sort(pages.begin(), pages.end(), [](const auto& a, const auto& b) { return a.index < b.index; });

    const auto collect = [&](omega::ShadowMapType type, const auto& entities)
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
                it->used_pixels += uint64_t(tile.size) * tile.size;
            }
        }
    };

    collect(omega::ShadowMapType::Directional, components.entities_with<omega::DirectionalShadow>());
    collect(omega::ShadowMapType::Spot, components.entities_with<omega::SpotShadow>());
    collect(omega::ShadowMapType::Point, components.entities_with<omega::PointShadow>());
    return pages;
}

AtlasStatistics make_atlas_statistics(const std::vector<DebugAtlasPage>& pages)
{
    AtlasStatistics result{};
    for (const auto& page : pages)
    {
        result.total_pixels += page.capacity();
        result.used_pixels += page.used_pixels;
        result.tile_count += page.tiles.size();
    }

    return result;
}

// Atlas capacity and allocation visualization
void render_atlas_usage(const char* id, uint64_t used, uint64_t capacity)
{
    const uint64_t free_pixels = capacity > used ? capacity - used : 0;
    const float occupancy = capacity > 0 ? float(double(used) / double(capacity)) : 0.0f;
    const SplitBar bar =
        draw_split_bar(id, occupancy, ImGui::GetFrameHeight() * 0.5f,
                       omega_editor::visualization_colors::u32(used > capacity ? omega_editor::semantic_colors::error
                                                                               : atlas_occupancy_color),
                       ImGui::GetColorU32(ImGuiCol_FrameBg));

    if (bar.hovered)
    {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(bar.first_hovered ? "Used space" : "Free space");
        ImGui::Text("%.2f Mpixels", double(bar.first_hovered ? used : free_pixels) / pixels_per_megapixel);
        ImGui::TextDisabled("Live tile area; free area does not guarantee a tile fits.");
        ImGui::EndTooltip();
    }

    if (capacity > 0)
        ImGui::TextDisabled("%.1f%% used | %.1f%% free", occupancy * 100.0f,
                            double(free_pixels) / double(capacity) * 100.0);
    else
        ImGui::TextDisabled("No allocated capacity.");

    if (used > capacity)
    {
        ImGui::TextColored(omega_editor::semantic_colors::error, "Reported tile area exceeds capacity.");
    }
}

void render_atlas_capacity(omega::ShadowMapGen& shadows, const std::vector<DebugAtlasPage>& pages)
{
    const AtlasStatistics stats = make_atlas_statistics(pages);
    const uint32_t page_budget = shadows.page_budget();
    const uint32_t allocated_pages = static_cast<uint32_t>(pages.size());
    const uint32_t available_slots = page_budget > allocated_pages ? page_budget - allocated_pages : 0;
    const uint64_t free_pixels = stats.total_pixels > stats.used_pixels ? stats.total_pixels - stats.used_pixels : 0;

    ImGui::SeparatorText("Allocated Capacity");
    if (begin_properties("AtlasCapacity"))
    {
        property("Allocated Pages");
        ImGui::Text("%u / %u", allocated_pages, page_budget);
        property("Maximum Pages");
        ImGui::Text("%u", shadows.atlas_settings().max_atlases);
        property("Available Slots");
        ImGui::Text("%u", available_slots);
        property("Allocated Tiles");
        ImGui::Text("%zu", stats.tile_count);
        property("Used Space");
        ImGui::Text("%.2f Mpixels", double(stats.used_pixels) / pixels_per_megapixel);
        property("Free Space");
        ImGui::Text("%.2f Mpixels", double(free_pixels) / pixels_per_megapixel);
        ImGui::EndTable();
    }

    render_atlas_usage("##AtlasOccupancy", stats.used_pixels, stats.total_pixels);
}

void render_shadow_tile_tooltip(omega::ShadowMapGen& shadows, const DebugShadowTile& tile)
{
    ImGui::BeginTooltip();
    ImGui::Text("%s shadow", shadow_type_name(tile.type));
    ImGui::Text("Entity: %u", tile.light.index);
    const char* view_label = tile.type == omega::ShadowMapType::Directional ? "Cascade"
                             : tile.type == omega::ShadowMapType::Point     ? "Face"
                                                                            : "View";
    ImGui::Text("%s: %u", view_label, tile.view_index);
    ImGui::Text("Tile: (%u, %u), %u x %u", tile.x, tile.y, tile.size, tile.size);
    ImGui::Text("Allocated resolution: %u", tile.size);

    if (shadows.is_pending(tile.type, tile.light))
        ImGui::TextColored(omega_editor::semantic_colors::pending, "Allocation pending");

    if (const auto* lod = shadows.lod_state(tile.type, tile.light))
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

void render_atlas_legend()
{
    constexpr omega::ShadowMapType types[] = {omega::ShadowMapType::Directional, omega::ShadowMapType::Spot,
                                              omega::ShadowMapType::Point};

    const float size = ImGui::GetTextLineHeight();
    const float spacing = ImGui::GetStyle().ItemSpacing.x;

    for (const auto type : types)
    {
        if (type != types[0])
            ImGui::SameLine(0.0f, spacing * 2.0f);

        ImGui::BeginGroup();

        const ImVec2 origin = ImGui::GetCursorScreenPos();

        ImGui::Dummy(ImVec2(size, size));

        ImGui::GetWindowDrawList()->AddRectFilled(origin, ImVec2(origin.x + size, origin.y + size),
                                                  shadow_tile_color(type), 2.0f);

        ImGui::SameLine(0.0f, spacing * 0.5f);
        ImGui::TextUnformatted(shadow_type_name(type));

        ImGui::EndGroup();
    }
}

void render_atlas_preview(omega::ShadowMapGen& shadows, const DebugAtlasPage& page)
{
    const float width = ImGui::GetContentRegionAvail().x;
    const float size = std::min(340.0f, width);
    if (size <= 0.0f || page.resolution == 0)
        return;

    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const ImVec2 origin(cursor.x + (width - size) * 0.5f, cursor.y);
    const ImVec2 end(origin.x + size, origin.y + size);
    ImGui::InvisibleButton("##AtlasPreview", ImVec2(width, size));

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const bool hovered = ImGui::IsItemHovered();
    const float scale = size / float(page.resolution);
    const DebugShadowTile* hovered_tile = nullptr;

    draw->AddRectFilled(origin, end, ImGui::GetColorU32(ImGuiCol_FrameBg), 3.0f);
    draw->PushClipRect(origin, end, true);
    for (const auto& tile : page.tiles)
    {
        const ImVec2 min(origin.x + float(tile.x) * scale, origin.y + float(tile.y) * scale);
        const ImVec2 max(min.x + float(tile.size) * scale, min.y + float(tile.size) * scale);

        // Keep separators inside the tile bounds and preserve small allocations
        const float tile_size = float(tile.size) * scale;
        const float inset = std::min(1.0f, tile_size * 0.2f);

        draw->AddRectFilled(min, max, IM_COL32(16, 20, 26, 255));

        draw->AddRectFilled(ImVec2(min.x + inset, min.y + inset), ImVec2(max.x - inset, max.y - inset),
                            shadow_tile_color(tile.type));

        if (hovered && ImGui::IsMouseHoveringRect(origin, end) && ImGui::IsMouseHoveringRect(min, max))
            hovered_tile = &tile;
    }

    if (hovered_tile)
    {
        const auto& tile = *hovered_tile;
        const ImVec2 min(origin.x + float(tile.x) * scale, origin.y + float(tile.y) * scale);
        const ImVec2 max(min.x + float(tile.size) * scale, min.y + float(tile.size) * scale);
        draw->AddRect(min, max, IM_COL32(16, 20, 26, 255), 0.0f, ImDrawFlags_None, 3.0f);
        draw->AddRect(min, max, IM_COL32(255, 255, 255, 255), 0.0f, ImDrawFlags_None, 1.5f);
    }

    draw->PopClipRect();
    draw->AddRect(origin, end, ImGui::GetColorU32(ImGuiCol_Border), 3.0f);

    if (hovered_tile)
        render_shadow_tile_tooltip(shadows, *hovered_tile);
}

void render_atlas_page(omega::ShadowMapGen& shadows, const DebugAtlasPage& page)
{
    ImGui::PushID(static_cast<int>(page.index));
    ImGui::PushID(static_cast<int>(page.generation));
    const std::string label = "Page " + std::to_string(page.index) + "###AtlasPage";
    if (ImGui::TreeNodeEx(label.c_str(), section_flags | ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (begin_properties("PageProperties"))
        {
            property("Resolution");
            ImGui::Text("%u x %u", page.resolution, page.resolution);
            property("Generation");
            ImGui::Text("%u", page.generation);
            property("Allocated Tiles");
            ImGui::Text("%zu", page.tiles.size());
            ImGui::EndTable();
        }

        render_atlas_usage("##PageOccupancy", page.used_pixels, page.capacity());
        ImGui::Spacing();
        render_atlas_preview(shadows, page);
        ImGui::TreePop();
    }

    ImGui::PopID();
    ImGui::PopID();
}

void atlas_property(const char* label)
{
    property(label);
    const float size = ImGui::GetTextLineHeight();
    ImGui::Dummy(ImVec2(size, ImGui::GetFrameHeight()));
    if (ImGui::IsItemVisible())
    {
        auto pos = ImGui::GetItemRectMin();
        pos.y += (ImGui::GetFrameHeight() - size) * 0.5f;
        omega_editor::icons::draw_warning(ImGui::GetWindowDrawList(), pos, size, IM_COL32(216, 175, 104, 255));
    }
    ImGui::SetItemTooltip("Changing this setting rebuilds the pipeline and clears render feature undo history.");
    ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
    ImGui::SetNextItemWidth(-1.0f);
}

bool edit_atlas_configuration(omega::ShadowMapGen& shadows)
{
    auto atlas = shadows.requested_atlas_settings();
    const auto& active = shadows.atlas_settings();
    bool changed = false;
    ImGui::SeparatorText("Atlas Configuration");
    if (begin_properties("AtlasConfiguration"))
    {
        atlas_property("Page Resolution");
        if (edit_resolution("##AtlasResolution", atlas.resolution, 512u, 8192u))
        {
            atlas.max_tile_resolution = std::min(atlas.max_tile_resolution, atlas.resolution);
            atlas.min_tile_resolution = std::min(atlas.min_tile_resolution, atlas.max_tile_resolution);
            changed = true;
        }
        ImGui::SetItemTooltip("Dimensions of each depth page. Smaller pages also limit tile size.");

        atlas_property("Maximum Pages");
        changed |= edit_count("##AtlasMaximum", atlas.max_atlases, 1u, shadows.atlas_page_limit());
        ImGui::SetItemTooltip("Descriptor capacity. Page Budget controls allocation within this limit.");

        atlas_property("Minimum Tile Resolution");
        changed |= edit_resolution("##AtlasMinTile", atlas.min_tile_resolution, 128u, atlas.max_tile_resolution);
        atlas_property("Maximum Tile Resolution");
        changed |=
            edit_resolution("##AtlasMaxTile", atlas.max_tile_resolution, atlas.min_tile_resolution, atlas.resolution);
        ImGui::EndTable();
    }

    const uint32_t budget = std::min(shadows.requested_page_budget(), atlas.max_atlases);
    const double mib = double(atlas.resolution) * atlas.resolution * 4.0 / (1024.0 * 1024.0);
    ImGui::TextDisabled("D32 estimate: %.1f MiB/page, %.1f MiB at budget", mib, mib * budget);

    if (changed)
        return shadows.set_atlas_configuration(atlas, budget);
    if (atlas != active)
    {
        ImGui::TextDisabled("Active: %u px, %u pages, tiles %u to %u px", active.resolution, active.max_atlases,
                            active.min_tile_resolution, active.max_tile_resolution);
        if (ImGui::Button("Retry pipeline rebuild"))
            shadows.set_atlas_configuration(atlas, budget);
        if (ImGui::Button("Use active atlas settings"))
            return shadows.set_atlas_configuration(active, shadows.page_budget());
    }
    return false;
}

bool edit_shadow_atlas(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    if (!ImGui::TreeNodeEx("Atlas", section_flags))
        return false;

    bool changed = edit_atlas_configuration(shadows);
    const uint32_t max_pages = shadows.atlas_settings().max_atlases;
    ImGui::BeginDisabled(shadows.requested_atlas_settings() != shadows.atlas_settings());
    ImGui::SeparatorText("Page Allocation");
    if (begin_properties("AtlasProperties"))
    {
        property("Page Budget");
        if (max_pages > 0)
        {
            uint32_t budget = shadows.page_budget();

            if (edit_count("##PageBudget", budget, 1u, static_cast<uint32_t>(max_pages)))
            {
                changed |= shadows.set_page_budget(budget);
            }

            ImGui::SetItemTooltip("Maximum number of physical atlas pages the allocator may create. "
                                  "Cannot be reduced below pages currently in use.");
        }
        else
        {
            ImGui::TextDisabled("No page capacity");
        }

        property("Descriptor Capacity");
        ImGui::Text("%u pages", max_pages);
        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::EndDisabled();
    if (ImGui::TreeNodeEx("Capacity & Usage", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
    {
        // Collect after applying the page budget; no stale placement data
        const auto pages = collect_atlas_pages(shadows, components);
        render_atlas_capacity(shadows, pages);
        ImGui::Spacing();
        ImGui::SeparatorText("Atlas Pages");

        if (pages.empty())
        {
            ImGui::TextDisabled("No shadow atlas pages allocated.");
        }
        else
        {
            render_atlas_legend();
            ImGui::Spacing();
            for (const auto& page : pages)
            {
                render_atlas_page(shadows, page);
                ImGui::Spacing();
            }
        }

        ImGui::TreePop();
    }

    ImGui::TreePop();
    return changed;
}

void render_shadow_overview(omega::ShadowMapGen& shadows)
{
    uint32_t allocated_pages = 0;
    for (const auto& page : shadows.atlas_pages())
    {
        (void)page;
        ++allocated_pages;
    }

    if (begin_overview("ShadowOverview"))
    {
        overview_column(0, "Atlas Pages");
        ImGui::Text("%u / %u", allocated_pages, shadows.page_budget());
        overview_column(1, "Adaptive Resolution");
        if (shadows.lod_settings().enabled)
            ImGui::TextColored(omega_editor::semantic_colors::success, "Enabled");
        else
            ImGui::TextDisabled("Disabled");
        ImGui::EndTable();
    }
}

} // namespace

namespace omega_editor
{

bool edit_shadow_map_gen(omega::ShadowMapGen& shadows, omega::ComponentSystem& components)
{
    ImGui::PushID(&shadows);
    render_shadow_overview(shadows);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    bool changed = edit_shadow_lod(shadows, components);

    ImGui::Spacing();

    changed |= edit_shadow_atlas(shadows, components);
    ImGui::PopID();
    return changed;
}

} // namespace omega_editor
