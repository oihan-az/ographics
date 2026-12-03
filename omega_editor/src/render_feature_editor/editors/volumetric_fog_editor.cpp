#include <omega/graphics/pipelines/raster_pipeline/features/volumetric_fog_feature.hpp>
#include <omega_editor/render_feature_editor/editors/volumetric_fog_editor.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace
{

// Common editor utilities

constexpr ImGuiTreeNodeFlags section_flags = ImGuiTreeNodeFlags_SpanAvailWidth;
constexpr uint32_t plot_sample_count = 128;
constexpr float pi = 3.14159265359f;

bool begin_properties(const char* id)
{
    const float available_width = ImGui::GetContentRegionAvail().x;
    const float label_width = std::min(ImGui::GetFontSize() * 10.0f, available_width * 0.45f);
    constexpr ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings;

    if (!ImGui::BeginTable(id, 2, flags))
        return false;

    ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, label_width);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
    return true;
}

void property(const char* label)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::TableSetColumnIndex(1);
    ImGui::SetNextItemWidth(-1.0f);
}

struct PlotArea
{
    ImDrawList* draw = nullptr;
    ImVec2 min;
    ImVec2 max;
    bool hovered = false;

    float width() const
    {
        return max.x - min.x;
    }

    float height() const
    {
        return max.y - min.y;
    }

    ImVec2 point(float x, float y) const
    {
        return ImVec2(min.x + x * width(), max.y - y * height());
    }

    float mouse_fraction() const
    {
        return std::clamp((ImGui::GetMousePos().x - min.x) / width(), 0.0f, 1.0f);
    }
};

PlotArea begin_plot(const char* id, float height, bool grid = true)
{
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float font_size = ImGui::GetFontSize();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, ImVec2(width, height));

    PlotArea plot{};
    plot.draw = ImGui::GetWindowDrawList();
    const float left_margin = std::min(font_size * 3.2f, width * 0.23f);
    const float right_margin = std::min(font_size * 1.2f, width * 0.08f);
    plot.min = ImVec2(origin.x + left_margin, origin.y + 4.0f);
    plot.max = ImVec2(origin.x + width - right_margin, origin.y + height - font_size - 8.0f);
    plot.hovered = ImGui::IsItemHovered() && ImGui::IsMouseHoveringRect(plot.min, plot.max);
    plot.draw->AddRectFilled(plot.min, plot.max, ImGui::GetColorU32(ImGuiCol_FrameBg), 3.0f);

    if (grid)
    {
        const ImU32 grid_color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.2f);
        for (uint32_t i = 1; i < 4; ++i)
        {
            const float t = float(i) / 4.0f;
            plot.draw->AddLine(plot.point(t, 0.0f), plot.point(t, 1.0f), grid_color);
            plot.draw->AddLine(plot.point(0.0f, t), plot.point(1.0f, t), grid_color);
        }
    }

    plot.draw->AddRect(plot.min, plot.max, ImGui::GetColorU32(ImGuiCol_Border), 3.0f);
    return plot;
}

void draw_plot_axes(const PlotArea& plot, float x_min, float x_max, float y_min, float y_max, bool vertical_axis = true)
{
    const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const uint32_t tick_count = plot.width() >= 180.0f ? 4u : 2u;

    for (uint32_t i = 0; i <= tick_count; ++i)
    {
        const float t = float(i) / float(tick_count);
        char label[32]{};
        std::snprintf(label, sizeof(label), "%.3g", std::lerp(x_min, x_max, t));
        const ImVec2 size = ImGui::CalcTextSize(label);
        const ImVec2 position = plot.point(t, 0.0f);
        plot.draw->AddText(ImVec2(position.x - size.x * 0.5f, position.y + 4.0f), color, label);
    }

    if (!vertical_axis)
        return;

    for (uint32_t i = 0; i <= 2; ++i)
    {
        const float t = float(i) / 2.0f;
        char label[32]{};
        std::snprintf(label, sizeof(label), "%.3g", std::lerp(y_min, y_max, t));
        const ImVec2 size = ImGui::CalcTextSize(label);
        const ImVec2 position = plot.point(0.0f, t);
        plot.draw->AddText(ImVec2(position.x - size.x - 6.0f, position.y - size.y * 0.5f), color, label);
    }
}

template <typename F> void draw_plot_curve(const PlotArea& plot, F&& evaluate, ImU32 color)
{
    std::array<ImVec2, plot_sample_count + 1> points{};
    for (uint32_t i = 0; i <= plot_sample_count; ++i)
    {
        const float x = float(i) / float(plot_sample_count);
        const float y = std::clamp(float(evaluate(x)), 0.0f, 1.0f);
        points[i] = plot.point(x, y);
    }

    plot.draw->PushClipRect(plot.min, plot.max, true);
    plot.draw->AddPolyline(points.data(), static_cast<int>(points.size()), color, ImDrawFlags_None, 2.0f);
    plot.draw->PopClipRect();
}

void draw_plot_cursor(const PlotArea& plot, float fraction, float value)
{
    const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    plot.draw->AddLine(plot.point(fraction, 0.0f), plot.point(fraction, 1.0f), color);
    plot.draw->AddCircleFilled(plot.point(fraction, std::clamp(value, 0.0f, 1.0f)), 3.5f,
                               ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
}

// Froxel grid

constexpr float distribution_epsilon = 1e-3f;

struct DepthDistribution
{
    double near_depth = 0.0;
    double far_depth = 0.0;
    double strength = 0.0;

    double fraction(double t) const
    {
        t = std::clamp(t, 0.0, 1.0);
        if (strength < distribution_epsilon)
            return t;

        return std::expm1(strength * t) / std::expm1(strength);
    }

    double depth(double t) const
    {
        return std::lerp(near_depth, far_depth, fraction(t));
    }

    double inverse(double depth) const
    {
        const double range = far_depth - near_depth;
        if (range <= 1e-6)
            return 0.0;

        const double t = std::clamp((depth - near_depth) / range, 0.0, 1.0);
        if (strength < distribution_epsilon)
            return t;

        return std::clamp(std::log1p(t * std::expm1(strength)) / strength, 0.0, 1.0);
    }
};

DepthDistribution make_depth_distribution(const omega::FroxelDepthRange& range,
                                          const omega::FroxelGridSettings& settings)
{
    DepthDistribution result{};
    result.near_depth = range.near_depth;
    result.far_depth = std::max(range.near_depth, std::min(range.far_depth, settings.max_distance));
    if (result.near_depth > 0.0 && result.far_depth > result.near_depth)
    {
        result.strength = double(settings.depth_distribution) * std::log(result.far_depth / result.near_depth);
    }

    return result;
}

void render_depth_slice_strip(const char* id, const DepthDistribution& distribution, uint32_t slice_count,
                              float visible_fraction)
{
    const PlotArea plot = begin_plot(id, 54.0f, false);
    const double visible_range = (distribution.far_depth - distribution.near_depth) * visible_fraction;
    const double visible_far = distribution.near_depth + visible_range;
    const ImU32 fill_a = ImGui::GetColorU32(ImGuiCol_Header, 0.35f);
    const ImU32 fill_b = ImGui::GetColorU32(ImGuiCol_Header, 0.75f);
    const ImU32 boundary_color = ImGui::GetColorU32(ImGuiCol_SliderGrabActive, 0.75f);
    float previous_boundary = plot.min.x - 2.0f;

    plot.draw->PushClipRect(plot.min, plot.max, true);
    for (uint32_t i = 0; i < slice_count; ++i)
    {
        const double near_depth = distribution.depth(double(i) / slice_count);
        const double far_depth = distribution.depth(double(i + 1u) / slice_count);
        if (near_depth >= visible_far)
            break;

        const float x0 = float((near_depth - distribution.near_depth) / visible_range);
        const float x1 = std::min(1.0f, float((far_depth - distribution.near_depth) / visible_range));
        const ImVec2 min = plot.point(x0, 1.0f);
        const ImVec2 max = plot.point(x1, 0.0f);
        if (max.x - min.x >= 1.0f)
            plot.draw->AddRectFilled(min, max, i % 2 == 0 ? fill_a : fill_b);

        // Avoid drawing multiple boundaries into the same pixel.
        if (min.x - previous_boundary >= 1.0f)
        {
            plot.draw->AddLine(ImVec2(min.x, plot.min.y), ImVec2(min.x, plot.max.y), boundary_color);
            previous_boundary = min.x;
        }
    }

    plot.draw->PopClipRect();
    draw_plot_axes(plot, float(distribution.near_depth), float(visible_far), 0.0f, 1.0f, false);
    if (!plot.hovered)
        return;

    const double hovered_depth = distribution.near_depth + visible_range * plot.mouse_fraction();
    const uint32_t slice = std::min(static_cast<uint32_t>(distribution.inverse(hovered_depth) * slice_count), slice_count - 1u);
    const double near_depth = distribution.depth(double(slice) / slice_count);
    const double far_depth = distribution.depth(double(slice + 1u) / slice_count);
    const float x0 = float((near_depth - distribution.near_depth) / visible_range);
    const float x1 = float((far_depth - distribution.near_depth) / visible_range);

    plot.draw->PushClipRect(plot.min, plot.max, true);
    plot.draw->AddRectFilled(plot.point(x0, 1.0f), plot.point(x1, 0.0f),
                             ImGui::GetColorU32(ImGuiCol_HeaderHovered, 0.8f));
    plot.draw->PopClipRect();

    ImGui::BeginTooltip();
    ImGui::Text("Slice %u / %u", slice + 1u, slice_count);
    ImGui::Separator();
    ImGui::Text("Near depth: %.5f", near_depth);
    ImGui::Text("Far depth:  %.5f", far_depth);
    ImGui::Text("Thickness:  %.5f", far_depth - near_depth);
    ImGui::EndTooltip();
}

void render_depth_distribution(const omega::VolumetricFogFeature& fog, const omega::FroxelGridSettings& settings)
{
    const DepthDistribution distribution = make_depth_distribution(fog.camera_depth_range(), settings);
    if (!std::isfinite(distribution.near_depth) || !std::isfinite(distribution.far_depth) ||
        distribution.far_depth <= distribution.near_depth || settings.depth_slices == 0)
    {
        ImGui::TextDisabled("No valid volumetric depth range.");
        return;
    }

    ImGui::SeparatorText("Depth Distribution");
    const PlotArea plot = begin_plot("##DepthDistribution", 150.0f);
    plot.draw->AddLine(plot.point(0.0f, 0.0f), plot.point(1.0f, 1.0f), ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.5f));
    draw_plot_curve(plot, [&distribution](float t) { return distribution.fraction(t); }, ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
    draw_plot_axes(plot, 0.0f, float(settings.depth_slices), float(distribution.near_depth), float(distribution.far_depth));

    if (plot.hovered)
    {
        const float t = plot.mouse_fraction();
        draw_plot_cursor(plot, t, float(distribution.fraction(t)));
        ImGui::BeginTooltip();
        ImGui::Text("Slice coordinate: %.2f", t * settings.depth_slices);
        ImGui::Text("Camera depth: %.5f", distribution.depth(t));
        ImGui::EndTooltip();
    }

    ImGui::TextDisabled("Slice index / camera-space depth");
    ImGui::Spacing();
    ImGui::TextUnformatted("Full depth range");
    render_depth_slice_strip("##FullDepthRange", distribution, settings.depth_slices, 1.0f);
    ImGui::TextUnformatted("Near range (first 10%)");
    render_depth_slice_strip("##NearDepthRange", distribution, settings.depth_slices, 0.1f);
    ImGui::Spacing();

    const double first_slice = distribution.depth(1.0 / settings.depth_slices) - distribution.near_depth;
    const double last_slice = distribution.far_depth - distribution.depth(double(settings.depth_slices - 1u) / settings.depth_slices);
    const double midpoint = (distribution.near_depth + distribution.far_depth) * 0.5;
    const double near_fraction = distribution.inverse(midpoint);

    if (begin_properties("DepthStatistics"))
    {
        property("Depth range");
        ImGui::Text("%.3f - %.3f", distribution.near_depth, distribution.far_depth);
        property("First slice");
        ImGui::Text("%.5f units", first_slice);
        property("Last slice");
        ImGui::Text("%.5f units", last_slice);
        property("Near half");
        ImGui::Text("%.1f%% of slices", near_fraction * 100.0);
        property("Far half");
        ImGui::Text("%.1f%% of slices", (1.0 - near_fraction) * 100.0);
        ImGui::EndTable();
    }

    ImGui::ProgressBar(float(near_fraction), ImVec2(-1.0f, 0.0f), "");
    ImGui::SetItemTooltip("Fraction of the depth grid allocated to the near half of the volumetric range.");
}

bool edit_depth_slices(uint32_t& depth_slices, uint32_t& preview_slices)
{
    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID value_id = ImGui::GetID("DepthSlicesValue");
    const ImGuiID editing_id = ImGui::GetID("DepthSlicesEditing");
    const bool was_editing = storage->GetBool(editing_id, false);
    int value = was_editing ? storage->GetInt(value_id, static_cast<int>(depth_slices)) : static_cast<int>(depth_slices);
    const bool edited = ImGui::SliderInt("##DepthSlices", &value, 16, 256, "%d", ImGuiSliderFlags_AlwaysClamp);
    const bool active = ImGui::IsItemActive();
    const bool commit = ImGui::IsItemDeactivatedAfterEdit() || (edited && !active);
    storage->SetInt(value_id, value);
    storage->SetBool(editing_id, active);
    preview_slices = static_cast<uint32_t>(value);
    ImGui::SetItemTooltip("Number of depth intervals in the froxel grid. "
                          "Resources are recreated when editing finishes.");

    if (!commit)
        return false;

    const uint32_t new_value = static_cast<uint32_t>(value);
    if (new_value == depth_slices)
        return false;

    depth_slices = new_value;
    return true;
}

void edit_froxel_grid(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Froxel Grid", section_flags))
        return;

    auto settings = fog.settings().grid;
    bool changed = false;
    uint32_t preview_slices = settings.depth_slices;

    if (begin_properties("GridProperties"))
    {
        property("Tile Size");
        constexpr uint32_t tile_sizes[] = {4, 8, 16, 32, 64};
        const std::string tile_preview =
            std::to_string(settings.tile_size) + " x " + std::to_string(settings.tile_size);
        if (ImGui::BeginCombo("##TileSize", tile_preview.c_str()))
        {
            for (uint32_t tile_size : tile_sizes)
            {
                const bool selected = tile_size == settings.tile_size;
                const std::string label = std::to_string(tile_size) + " x " + std::to_string(tile_size);
                if (ImGui::Selectable(label.c_str(), selected) && !selected)
                {
                    settings.tile_size = tile_size;
                    changed = true;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::SetItemTooltip(
            "Screen-space size of a froxel. Smaller tiles increase spatial resolution and GPU workload.");

        property("Depth Slices");
        changed |= edit_depth_slices(settings.depth_slices, preview_slices);
        property("Maximum Distance");
        changed |= ImGui::DragFloat("##MaximumDistance", &settings.max_distance, 1.0f, 0.1f, 10000.0f, "%.1f",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Maximum camera-space depth covered by the volumetric grid.");
        property("Depth Distribution");
        changed |= ImGui::SliderFloat("##DepthDistribution", &settings.depth_distribution, 0.0f, 2.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Zero produces linear slicing. One produces standard logarithmic slicing. "
                              "Higher values concentrate resolution near the camera.");
        ImGui::EndTable();
    }

    if (changed)
        fog.set_froxel_grid(settings);

    auto preview = settings;
    preview.depth_slices = preview_slices;
    ImGui::Spacing();
    if (preview_slices != settings.depth_slices)
    {
        ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram), "Previewing %u depth slices", preview_slices);
    }
    render_depth_distribution(fog, preview);
    ImGui::TreePop();
}

// Medium

void render_transmittance(const omega::VolumetricMediumSettings& settings, float max_distance)
{
    ImGui::TextUnformatted("Transmittance");
    const PlotArea plot = begin_plot("##Transmittance", 130.0f);
    const auto evaluate = [&](float t) { return std::exp(-settings.extinction * max_distance * t); };
    draw_plot_curve(plot, evaluate, ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
    draw_plot_axes(plot, 0.0f, max_distance, 0.0f, 1.0f);
    if (plot.hovered)
    {
        const float t = plot.mouse_fraction();
        const float transmittance = evaluate(t);
        draw_plot_cursor(plot, t, transmittance);
        ImGui::BeginTooltip();
        ImGui::Text("Ray distance: %.2f", t * max_distance);
        ImGui::Text("Transmittance: %.2f%%", transmittance * 100.0f);
        ImGui::Text("Optical depth: %.4f", settings.extinction * max_distance * t);
        ImGui::EndTooltip();
    }

    ImGui::TextDisabled("T(d) = exp(-extinction * d)");
    ImGui::SetItemTooltip("Reference transmittance through a homogeneous medium at the base extinction.");
    if (settings.extinction > 0.0f)
    {
        ImGui::TextDisabled("Mean free path: %.2f units", 1.0f / settings.extinction);
        ImGui::TextDisabled("Half-transmittance distance: %.2f units", std::log(2.0f) / settings.extinction);
    }
    else
    {
        ImGui::TextDisabled("Transparent medium");
    }
}

float height_density(float height, const omega::VolumetricMediumSettings& settings)
{
    return std::exp(-std::max(height - settings.base_height, 0.0f) * settings.height_falloff);
}

void render_height_density(const omega::VolumetricMediumSettings& settings, float max_distance)
{
    const float span = std::max(10.0f, max_distance * 0.5f);
    const float min_height = std::min(0.0f, settings.base_height) - span * 0.25f;
    const float max_height = std::max(0.0f, settings.base_height) + span * 0.75f;
    ImGui::TextUnformatted("Height Density");
    const PlotArea plot = begin_plot("##HeightDensity", 140.0f);
    const auto evaluate = [&](float t) { return height_density(std::lerp(min_height, max_height, t), settings); };
    draw_plot_curve(plot, evaluate, ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
    draw_plot_axes(plot, min_height, max_height, 0.0f, 1.0f);
    const float base_fraction = (settings.base_height - min_height) / (max_height - min_height);
    plot.draw->AddLine(plot.point(base_fraction, 0.0f), plot.point(base_fraction, 1.0f),
                       ImGui::GetColorU32(ImGuiCol_PlotHistogram));

    if (settings.height_falloff > 0.0f)
    {
        const float half_height = settings.base_height + std::log(2.0f) / settings.height_falloff;
        if (half_height <= max_height)
        {
            const float fraction = (half_height - min_height) / (max_height - min_height);
            plot.draw->AddCircleFilled(plot.point(fraction, 0.5f), 3.5f, ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
        }
    }
    if (plot.hovered)
    {
        const float t = plot.mouse_fraction();
        const float height = std::lerp(min_height, max_height, t);
        const float density = evaluate(t);
        draw_plot_cursor(plot, t, density);
        ImGui::BeginTooltip();
        ImGui::Text("World height: %.3f", height);
        ImGui::Text("Relative density: %.2f%%", density * 100.0f);
        ImGui::Text("Extinction: %.5f", settings.extinction * density);
        ImGui::EndTooltip();
    }
    ImGui::TextDisabled("World height / relative density");
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("density(y) = exp(-max(y - base, 0) * falloff)");
    ImGui::PopTextWrapPos();
    if (settings.height_falloff > 0.0f)
    {
        ImGui::TextDisabled("Half-density height: %.2f units above base", std::log(2.0f) / settings.height_falloff);
    }
    else
    {
        ImGui::TextDisabled("Homogeneous medium");
    }
}

float phase_henyey_greenstein(float cos_theta, float anisotropy)
{
    const float g = std::clamp(anisotropy, -0.99f, 0.99f);
    const float g2 = g * g;
    cos_theta = std::clamp(cos_theta, -1.0f, 1.0f);
    const float denominator = std::max(1.0f + g2 - 2.0f * g * cos_theta, 1e-6f);
    return (1.0f - g2) / (4.0f * pi * denominator * std::sqrt(denominator));
}

void render_phase_function(float anisotropy)
{
    ImGui::TextUnformatted("Scattering Phase Function");
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float height = std::min(width, 180.0f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 center(origin.x + width * 0.5f, origin.y + height * 0.5f);
    ImGui::InvisibleButton("##PhaseFunction", ImVec2(width, height));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float radius = std::max(1.0f, std::min(width, height) * 0.5f - 18.0f);
    const ImU32 grid_color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.3f);
    const ImU32 curve_color = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);
    draw->AddRectFilled(origin, ImVec2(origin.x + width, origin.y + height), ImGui::GetColorU32(ImGuiCol_FrameBg), 3.0f);
    for (uint32_t i = 1; i <= 4; ++i)
        draw->AddCircle(center, radius * float(i) / 4.0f, grid_color, 64);
    draw->AddLine(ImVec2(center.x - radius, center.y), ImVec2(center.x + radius, center.y), grid_color);
    draw->AddLine(ImVec2(center.x, center.y - radius), ImVec2(center.x, center.y + radius), grid_color);

    const float forward = phase_henyey_greenstein(1.0f, anisotropy);
    const float backward = phase_henyey_greenstein(-1.0f, anisotropy);
    const float perpendicular = phase_henyey_greenstein(0.0f, anisotropy);
    const float peak = std::max(forward, backward);
    std::array<ImVec2, plot_sample_count> points{};
    for (uint32_t i = 0; i < plot_sample_count; ++i)
    {
        const float angle = 2.0f * pi * float(i) / float(plot_sample_count);
        const float r = radius * phase_henyey_greenstein(std::cos(angle), anisotropy) / peak;
        points[i] = ImVec2(center.x + std::cos(angle) * r, center.y - std::sin(angle) * r);
    }
    draw->AddPolyline(points.data(), static_cast<int>(points.size()), curve_color, ImDrawFlags_Closed, 2.0f);
    draw->AddCircleFilled(center, 2.5f, ImGui::GetColorU32(ImGuiCol_TextDisabled));
    if (width >= 180.0f)
    {
        const ImU32 text_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const ImVec2 backward_size = ImGui::CalcTextSize("180 deg");
        const ImVec2 forward_size = ImGui::CalcTextSize("0 deg");
        draw->AddText(ImVec2(origin.x + 8.0f, center.y - backward_size.y * 0.5f), text_color, "180 deg");
        draw->AddText(ImVec2(origin.x + width - forward_size.x - 8.0f, center.y - forward_size.y * 0.5f), text_color,
                      "0 deg");
    }
    ImGui::TextDisabled("Backward / Forward");
    ImGui::SameLine();
    ImGui::TextDisabled("(Normalized)");
    if (begin_properties("PhaseStatistics"))
    {
        property("Forward");
        ImGui::Text("%.5g sr^-1", forward);
        property("Perpendicular");
        ImGui::Text("%.5g sr^-1", perpendicular);
        property("Backward");
        ImGui::Text("%.5g sr^-1", backward);
        ImGui::EndTable();
    }
}

void edit_volumetric_medium(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Medium", section_flags))
        return;

    auto settings = fog.settings().medium;
    bool changed = false;
    ImGui::SeparatorText("Optical Properties");
    if (begin_properties("OpticalProperties"))
    {
        property("Extinction");
        changed |= ImGui::DragFloat("##Extinction", &settings.extinction, 0.001f, 0.0f, 10.0f, "%.4f",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Combined absorption and scattering coefficient at the base height.");
        property("Scattering Albedo");
        changed |= ImGui::ColorEdit3("##ScatteringAlbedo", &settings.scattering_albedo.x, ImGuiColorEditFlags_Float);
        ImGui::SetItemTooltip("Fraction of extinction caused by scattering rather than absorption. "
                              "Black represents pure absorption; white represents pure scattering.");
        ImGui::EndTable();
    }
    if (begin_properties("OpticalStatistics"))
    {
        property("Scattering");
        ImGui::Text("%.4f / %.4f / %.4f", settings.extinction * settings.scattering_albedo.x,
                    settings.extinction * settings.scattering_albedo.y,
                    settings.extinction * settings.scattering_albedo.z);
        property("Absorption");
        ImGui::Text("%.4f / %.4f / %.4f", settings.extinction * (1.0f - settings.scattering_albedo.x),
                    settings.extinction * (1.0f - settings.scattering_albedo.y),
                    settings.extinction * (1.0f - settings.scattering_albedo.z));
        ImGui::EndTable();
    }
    render_transmittance(settings, fog.settings().grid.max_distance);
    ImGui::Spacing();
    ImGui::SeparatorText("Height Fog");
    if (begin_properties("HeightProperties"))
    {
        property("Base Height");
        changed |= ImGui::DragFloat("##BaseHeight", &settings.base_height, 0.1f, 0.0f, 0.0f, "%.2f");
        ImGui::SetItemTooltip("World-space height at which the medium starts decreasing in density. "
                              "Density remains constant below this height.");
        property("Height Falloff");
        changed |= ImGui::DragFloat("##HeightFalloff", &settings.height_falloff, 0.005f, 0.0f, 10.0f, "%.4f",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Exponential density falloff above the base height. Zero produces a homogeneous medium.");
        ImGui::EndTable();
    }
    render_height_density(settings, fog.settings().grid.max_distance);
    ImGui::Spacing();
    ImGui::SeparatorText("Scattering");
    if (begin_properties("ScatteringProperties"))
    {
        property("Anisotropy");
        changed |= ImGui::SliderFloat("##Anisotropy", &settings.anisotropy, -0.99f, 0.99f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Henyey-Greenstein phase function anisotropy. Negative values favor backward scattering, "
                              "zero is isotropic, and positive values favor forward scattering.");
        ImGui::EndTable();
    }
    render_phase_function(settings.anisotropy);
    if (changed)
        fog.set_medium(settings);
    ImGui::TreePop();
}

// Lighting

constexpr float cone_epsilon = 1e-4f;
constexpr float rms_to_sphere_radius = 1.2909944487f;
constexpr int cone_min_samples = 1;
constexpr int cone_max_samples = 5;
constexpr float cone_min_transition_width = 0.01f;

struct QuadratureSample
{
    float node;
    float weight;
};

// Same packed Gauss-Legendre rules as math/gauss_legendre.hlsli.
constexpr QuadratureSample gauss_legendre_rules[] = {{0.0f, 2.0f},
                                                     {-0.5773502692f, 1.0f},
                                                     {0.5773502692f, 1.0f},
                                                     {-0.7745966692f, 5.0f / 9.0f},
                                                     {0.0f, 8.0f / 9.0f},
                                                     {0.7745966692f, 5.0f / 9.0f},
                                                     {-0.8611363116f, 0.3478548451f},
                                                     {-0.3399810436f, 0.6521451549f},
                                                     {0.3399810436f, 0.6521451549f},
                                                     {0.8611363116f, 0.3478548451f},
                                                     {-0.9061798459f, 0.2369268851f},
                                                     {-0.5384693101f, 0.4786286705f},
                                                     {0.0f, 0.5688888889f},
                                                     {0.5384693101f, 0.4786286705f},
                                                     {0.9061798459f, 0.2369268851f}};

QuadratureSample gauss_legendre_sample(uint32_t order, uint32_t index)
{
    return gauss_legendre_rules[order * (order - 1u) / 2u + index];
}

float circle_intersection_area(float radius_a, float radius_b, float distance)
{
    if (radius_a <= 0.0f || radius_b <= 0.0f || distance >= radius_a + radius_b)
        return 0.0f;

    if (distance <= std::abs(radius_a - radius_b))
    {
        const float radius = std::min(radius_a, radius_b);
        return pi * radius * radius;
    }

    const float a2 = radius_a * radius_a;
    const float b2 = radius_b * radius_b;
    const float d2 = distance * distance;
    const float angle_a = std::acos(std::clamp((d2 + a2 - b2) / (2.0f * distance * radius_a), -1.0f, 1.0f));
    const float angle_b = std::acos(std::clamp((d2 + b2 - a2) / (2.0f * distance * radius_b), -1.0f, 1.0f));
    const float determinant = (-distance + radius_a + radius_b) * (distance + radius_a - radius_b) *
                              (distance - radius_a + radius_b) * (distance + radius_a + radius_b);
    return a2 * angle_a + b2 * angle_b - 0.5f * std::sqrt(std::max(determinant, 0.0f));
}

float cone_half_angle_tangent(float cone_cos)
{
    return std::sqrt(std::max(1.0f - cone_cos * cone_cos, 0.0f)) / std::max(cone_cos, cone_epsilon);
}

float sphere_cone_coverage(float axial_distance, float radial_distance, float outer_cos, float inner_cos,
                           uint32_t axial_samples, uint32_t angular_samples)
{
    const float near_depth = std::max(axial_distance - 1.0f, 0.0f);
    const float far_depth = axial_distance + 1.0f;
    if (far_depth <= near_depth)
        return 0.0f;

    axial_samples = std::clamp(axial_samples, uint32_t(cone_min_samples), uint32_t(cone_max_samples));
    angular_samples = std::clamp(angular_samples, uint32_t(cone_min_samples), uint32_t(cone_max_samples));
    const float cosine_range = std::max(inner_cos - outer_cos, cone_epsilon);
    const float center_depth = (near_depth + far_depth) * 0.5f;
    const float half_depth = (far_depth - near_depth) * 0.5f;
    float integrated_area = 0.0f;

    for (uint32_t i = 0; i < axial_samples; ++i)
    {
        const auto axial = gauss_legendre_sample(axial_samples, i);
        const float axial_depth = center_depth + half_depth * axial.node;
        const float offset = axial_depth - axial_distance;
        const float footprint_radius = std::sqrt(std::max(1.0f - offset * offset, 0.0f));
        float area = 0.0f;

        for (uint32_t j = 0; j < angular_samples; ++j)
        {
            const auto angular = gauss_legendre_sample(angular_samples, j);
            const float threshold = angular.node * 0.5f + 0.5f;
            const float cone_cos = outer_cos + cosine_range * threshold;
            if (cone_cos >= 1.0f)
                continue;

            const float cone_radius = axial_depth * cone_half_angle_tangent(cone_cos);
            area += circle_intersection_area(footprint_radius, cone_radius, radial_distance) * (angular.weight * 0.5f);
        }
        integrated_area += area * axial.weight;
    }

    return std::clamp(integrated_area * half_depth / (4.0f * pi / 3.0f), 0.0f, 1.0f);
}

float spot_cone_filter_weight(float relative_cone_radius, const omega::VolumetricLightingSettings& settings)
{
    const float t = std::clamp((relative_cone_radius - settings.spot_cone_filter_start) /
                                   (settings.spot_cone_filter_end - settings.spot_cone_filter_start),
                               0.0f, 1.0f);
    return 1.0f - t * t * (3.0f - 2.0f * t);
}

float punctual_attenuation_retention(float distance, float scale)
{
    if (scale <= 0.0f)
        return 1.0f;

    const float distance_squared = distance * distance;
    const float radius_squared = scale * scale;
    return distance_squared / (distance_squared + radius_squared);
}

void render_punctual_attenuation(float scale)
{
    ImGui::SeparatorText("Retained Illumination");
    constexpr float max_distance = 6.0f;
    const PlotArea plot = begin_plot("##PunctualAttenuation", 140.0f);
    const auto evaluate = [&](float t) { return punctual_attenuation_retention(t * max_distance, scale); };
    plot.draw->AddLine(plot.point(0.0f, 1.0f), plot.point(1.0f, 1.0f), ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.5f));
    draw_plot_curve(plot, evaluate, ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
    draw_plot_axes(plot, 0.0f, max_distance, 0.0f, 100.0f);

    if (scale > 0.0f && scale <= max_distance)
    {
        const float fraction = scale / max_distance;
        plot.draw->AddLine(plot.point(fraction, 0.0f), plot.point(fraction, 1.0f),
                           ImGui::GetColorU32(ImGuiCol_PlotHistogram, 0.7f));
        plot.draw->AddCircleFilled(plot.point(fraction, 0.5f), 3.5f, ImGui::GetColorU32(ImGuiCol_PlotHistogram));
    }
    if (plot.hovered)
    {
        const float fraction = plot.mouse_fraction();
        const float distance = fraction * max_distance;
        const float retention = evaluate(fraction);
        draw_plot_cursor(plot, fraction, retention);
        ImGui::BeginTooltip();
        ImGui::Text("Distance: %.3f froxel radii", distance);
        ImGui::Text("Retained illumination: %.2f%%", retention * 100.0f);
        ImGui::Text("Attenuation reduction: %.2f%%", (1.0f - retention) * 100.0f);
        ImGui::EndTooltip();
    }
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("Distance / froxel radius");
    ImGui::TextDisabled("A(d, r) = 1 / (d^2 + r^2)");
    ImGui::PopTextWrapPos();
}

bool edit_quadrature_order(const char* id, uint32_t& order)
{
    int value = static_cast<int>(order);
    if (!ImGui::SliderInt(id, &value, cone_min_samples, cone_max_samples, "%d", ImGuiSliderFlags_AlwaysClamp))
        return false;

    order = static_cast<uint32_t>(value);
    return true;
}

void render_spot_cone_filter_transition(const omega::VolumetricLightingSettings& settings)
{
    ImGui::TextUnformatted("Adaptive Filter Weight");
    const float max_radius = std::max(3.0f, settings.spot_cone_filter_end * 1.25f);
    const PlotArea plot = begin_plot("##ConeFilterTransition", 130.0f);
    const auto evaluate = [&](float t)
    { return settings.spot_cone_filter_scale > 0.0f ? spot_cone_filter_weight(t * max_radius, settings) : 0.0f; };
    draw_plot_curve(plot, evaluate, ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
    draw_plot_axes(plot, 0.0f, max_radius, 0.0f, 100.0f);
    const ImU32 marker = ImGui::GetColorU32(ImGuiCol_PlotHistogram, 0.7f);
    const float start = settings.spot_cone_filter_start / max_radius;
    const float end = settings.spot_cone_filter_end / max_radius;
    plot.draw->AddLine(plot.point(start, 0.0f), plot.point(start, 1.0f), marker);
    plot.draw->AddLine(plot.point(end, 0.0f), plot.point(end, 1.0f), marker);
    if (plot.hovered)
    {
        const float t = plot.mouse_fraction();
        const float weight = evaluate(t);
        draw_plot_cursor(plot, t, weight);
        ImGui::BeginTooltip();
        ImGui::Text("Cone / footprint radius: %.3f", t * max_radius);
        ImGui::Text("Filtered: %.2f%%", weight * 100.0f);
        ImGui::Text("Point sampled: %.2f%%", (1.0f - weight) * 100.0f);
        ImGui::EndTooltip();
    }
    ImGui::TextDisabled("Cone radius / sphere radius");
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("w = 1 - smoothstep(start, end, cone / footprint)");
    ImGui::PopTextWrapPos();
}

struct ConePreviewState
{
    float outer_angle = 10.0f;
    float inner_angle = 5.0f;
    float radial_distance = 0.0f;
    float axial_distance = 2.0f;
};

ConePreviewState load_cone_preview_state()
{
    ImGuiStorage* storage = ImGui::GetStateStorage();
    ConePreviewState state{};
    state.outer_angle = storage->GetFloat(ImGui::GetID("ConePreviewOuter"), state.outer_angle);
    state.inner_angle = storage->GetFloat(ImGui::GetID("ConePreviewInner"), state.inner_angle);
    state.radial_distance = storage->GetFloat(ImGui::GetID("ConePreviewRadial"), state.radial_distance);
    state.axial_distance = storage->GetFloat(ImGui::GetID("ConePreviewAxial"), state.axial_distance);
    return state;
}

void store_cone_preview_state(const ConePreviewState& state)
{
    ImGuiStorage* storage = ImGui::GetStateStorage();
    storage->SetFloat(ImGui::GetID("ConePreviewOuter"), state.outer_angle);
    storage->SetFloat(ImGui::GetID("ConePreviewInner"), state.inner_angle);
    storage->SetFloat(ImGui::GetID("ConePreviewRadial"), state.radial_distance);
    storage->SetFloat(ImGui::GetID("ConePreviewAxial"), state.axial_distance);
}

void render_spot_cone_coverage(const omega::VolumetricLightingSettings& settings)
{
    ImGui::SeparatorText("Cone Coverage Preview");
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("Illustrative footprint with an RMS radius of one. Preview controls do not modify any light.");
    ImGui::PopTextWrapPos();

    ConePreviewState state = load_cone_preview_state();
    if (begin_properties("ConePreviewProperties"))
    {
        property("Outer Half-angle");
        ImGui::SliderFloat("##PreviewOuterAngle", &state.outer_angle, 1.0f, 80.0f, "%.1f deg",
                           ImGuiSliderFlags_AlwaysClamp);
        state.inner_angle = std::min(state.inner_angle, state.outer_angle);
        property("Inner Half-angle");
        ImGui::SliderFloat("##PreviewInnerAngle", &state.inner_angle, 0.0f, state.outer_angle, "%.1f deg",
                           ImGuiSliderFlags_AlwaysClamp);
        property("Radial Offset");
        ImGui::SliderFloat("##PreviewRadialDistance", &state.radial_distance, 0.0f, 4.0f, "%.2f RMS",
                           ImGuiSliderFlags_AlwaysClamp);
        property("Axial Distance");
        ImGui::SliderFloat("##PreviewAxialDistance", &state.axial_distance, -2.0f, 30.0f, "%.2f RMS",
                           ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndTable();
    }
    store_cone_preview_state(state);

    const float radius = rms_to_sphere_radius * settings.spot_cone_filter_scale;
    if (radius <= cone_epsilon)
    {
        ImGui::TextDisabled("Cone filtering disabled.");
        return;
    }

    const float outer_cos = std::cos(state.outer_angle * pi / 180.0f);
    const float inner_cos = std::cos(state.inner_angle * pi / 180.0f);
    const float tangent = cone_half_angle_tangent(outer_cos);
    const auto coverage = [&](float axial)
    {
        return sphere_cone_coverage(axial / radius, state.radial_distance / radius, outer_cos, inner_cos,
                                    settings.spot_cone_axial_samples, settings.spot_cone_angular_samples);
    };
    const auto center_sample = [&](float axial)
    {
        const float length_squared = axial * axial + state.radial_distance * state.radial_distance;
        const float cosine = axial / std::sqrt(std::max(length_squared, 1e-8f));
        return std::clamp((cosine - outer_cos) / std::max(inner_cos - outer_cos, cone_epsilon), 0.0f, 1.0f);
    };
    const auto weight = [&](float axial)
    { return spot_cone_filter_weight(std::max(axial, 0.0f) * tangent / radius, settings); };
    const auto filtered = [&](float axial) { return std::lerp(center_sample(axial), coverage(axial), weight(axial)); };

    // Fixed range for comparison while tuning the shader settings.
    constexpr float min_depth = -2.0f;
    constexpr float max_depth = 30.0f;
    const PlotArea plot = begin_plot("##ConeCoverage", 150.0f);
    const ImU32 center_color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.65f);
    const ImU32 filtered_color = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);
    const ImU32 coverage_color = ImGui::GetColorU32(ImGuiCol_PlotHistogram);
    draw_plot_curve(plot, [&](float t) { return center_sample(std::lerp(min_depth, max_depth, t)); }, center_color);
    draw_plot_curve(plot, [&](float t) { return coverage(std::lerp(min_depth, max_depth, t)); }, coverage_color);
    draw_plot_curve(plot, [&](float t) { return filtered(std::lerp(min_depth, max_depth, t)); }, filtered_color);
    draw_plot_axes(plot, min_depth, max_depth, 0.0f, 100.0f);
    const float selected = (state.axial_distance - min_depth) / (max_depth - min_depth);
    draw_plot_cursor(plot, selected, filtered(state.axial_distance));
    if (plot.hovered)
    {
        const float depth = std::lerp(min_depth, max_depth, plot.mouse_fraction());
        ImGui::BeginTooltip();
        ImGui::Text("Axial distance: %.3f RMS", depth);
        ImGui::Text("Center sample: %.3f%%", center_sample(depth) * 100.0f);
        ImGui::Text("Sphere coverage: %.3f%%", coverage(depth) * 100.0f);
        ImGui::Text("Filter weight: %.3f%%", weight(depth) * 100.0f);
        ImGui::Text("Blended: %.3f%%", filtered(depth) * 100.0f);
        ImGui::EndTooltip();
    }
    ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled), "Center sample");
    ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram), "Sphere coverage");
    ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_SliderGrabActive), "Blended attenuation");
    ImGui::TextDisabled("Axial distance / original RMS radius");

    if (begin_properties("ConeCoverageStatistics"))
    {
        property("Sphere Radius");
        ImGui::Text("%.3f RMS", radius);
        property("Fully Filtered To");
        ImGui::Text("%.3f RMS", settings.spot_cone_filter_start * radius / tangent);
        property("Unfiltered From");
        ImGui::Text("%.3f RMS", settings.spot_cone_filter_end * radius / tangent);
        property("Sphere Coverage");
        ImGui::Text("%.4f%%", coverage(state.axial_distance) * 100.0f);
        property("Filter Weight");
        ImGui::Text("%.2f%%", weight(state.axial_distance) * 100.0f);
        property("Blended Attenuation");
        ImGui::Text("%.4f%%", filtered(state.axial_distance) * 100.0f);
        ImGui::EndTable();
    }
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("Angular attenuation only. The blended curve uses the center instead of the jittered sample. "
                        "Distance attenuation, shadows and phase are not represented.");
    ImGui::PopTextWrapPos();
}

void edit_volumetric_lighting(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Lighting", section_flags))
        return;

    auto settings = fog.settings().lighting;
    bool changed = false;
    ImGui::SeparatorText("Punctual Attenuation");
    if (begin_properties("LightingProperties"))
    {
        property("Attenuation Scale");
        changed |= ImGui::SliderFloat("##PunctualAttenuationScale", &settings.punctual_attenuation_scale, 0.0f, 3.0f,
                                      "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip(
            "Regularizes inverse-square attenuation according to the world-space froxel sampling footprint. "
            "Higher values reduce near-source variance at the expense of peak illumination.");
        property("Regularization");
        if (settings.punctual_attenuation_scale > 0.0f)
            ImGui::TextUnformatted("Froxel RMS radius");
        else
            ImGui::TextDisabled("Disabled");
        property("Affected Lights");
        ImGui::TextUnformatted("Point / Spot");
        property("Surface Lighting");
        ImGui::TextDisabled("Unaffected");
        ImGui::EndTable();
    }
    ImGui::Spacing();
    render_punctual_attenuation(settings.punctual_attenuation_scale);
    ImGui::Spacing();
    ImGui::SeparatorText("Spotlight Cone Filtering");
    if (begin_properties("SpotConeFilterProperties"))
    {
        property("Cone Filter Scale");
        changed |= ImGui::SliderFloat("##SpotConeFilterScale", &settings.spot_cone_filter_scale, 0.0f, 2.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip(
            "Estimates spotlight cone coverage over the froxel sampling footprint. "
            "Reduces variance when a narrow cone is smaller than the froxel. Zero disables filtering.");

        ImGui::BeginDisabled(settings.spot_cone_filter_scale <= 0.0f);
        property("Full Filter Until");
        changed |= ImGui::SliderFloat("##ConeFilterStart", &settings.spot_cone_filter_start, 0.0f,
                                      std::max(0.0f, settings.spot_cone_filter_end - cone_min_transition_width), "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Apply full filtering when the cone radius / sphere radius is at or below this value.");
        property("Disable Filter At");
        changed |= ImGui::SliderFloat("##ConeFilterEnd", &settings.spot_cone_filter_end,
                                      settings.spot_cone_filter_start + cone_min_transition_width,
                                      std::max(8.0f, settings.spot_cone_filter_start + cone_min_transition_width),
                                      "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Fade to ordinary point-sampled attenuation by this cone-to-footprint radius ratio.");
        property("Axial Samples");
        changed |= edit_quadrature_order("##ConeAxialSamples", settings.spot_cone_axial_samples);
        ImGui::SetItemTooltip(
            "Gauss-Legendre order along the light axis. Higher orders can improve coverage accuracy, at greater cost.");
        property("Angular Samples");
        changed |= edit_quadrature_order("##ConeAngularSamples", settings.spot_cone_angular_samples);
        ImGui::SetItemTooltip("Gauss-Legendre order for the inner-to-outer cosine falloff integral.");
        ImGui::EndDisabled();
        property("Filter Type");
        ImGui::TextUnformatted("Spherical coverage");
        property("Affected Lights");
        ImGui::TextUnformatted("Spot");
        property("Sampling");
        ImGui::Text("%u axial / %u angular", settings.spot_cone_axial_samples, settings.spot_cone_angular_samples);
        property("Section Tests");
        ImGui::Text("%u maximum", settings.spot_cone_axial_samples * settings.spot_cone_angular_samples);
        ImGui::SetItemTooltip("Maximum circle-section evaluations per filtered spotlight and froxel; not GPU timing.");
        ImGui::EndTable();
    }
    if (changed)
        fog.set_lighting(settings);
    ImGui::Spacing();
    render_spot_cone_filter_transition(settings);
    ImGui::Spacing();
    render_spot_cone_coverage(settings);
    ImGui::TreePop();
}

// Sampling and temporal accumulation

constexpr uint32_t jitter_sequence_period = 256;
constexpr uint32_t jitter_octant_count = 8;
constexpr uint32_t jitter_octant_block_count = jitter_sequence_period / jitter_octant_count;
constexpr uint32_t jitter_octant_order[jitter_octant_count] = {0u, 7u, 1u, 2u, 4u, 3u, 6u, 5u};
constexpr float jitter_golden_ratio = 1.220744084605759f;
constexpr float jitter_sequence_x = 1.0f / jitter_golden_ratio;
constexpr float jitter_sequence_y = 1.0f / (jitter_golden_ratio * jitter_golden_ratio);
constexpr float jitter_sequence_z = 1.0f / (jitter_golden_ratio * jitter_golden_ratio * jitter_golden_ratio);
constexpr float jitter_default_frequency = 8.0f;
constexpr float jitter_min_frequency = 1.0f;
constexpr float jitter_max_frequency = 60.0f;
constexpr float jitter_min_sample_opacity = 0.005f;
const ImVec4 jitter_current_color(0.90f, 0.68f, 0.35f, 1.0f);
constexpr uint32_t temporal_preview_frames = 60;

struct JitterSample
{
    float x;
    float y;
    float z;
};

struct JitterPreviewState
{
    float frequency = jitter_default_frequency;
    float accumulator = 0.0f;
    uint32_t frame_index = 0;
    bool paused = false;
};

JitterPreviewState load_jitter_preview_state()
{
    ImGuiStorage* storage = ImGui::GetStateStorage();
    JitterPreviewState state{};
    state.frequency = storage->GetFloat(ImGui::GetID("JitterPreviewFrequency"), jitter_default_frequency);
    state.accumulator = storage->GetFloat(ImGui::GetID("JitterPreviewAccumulator"), 0.0f);
    state.frame_index = static_cast<uint32_t>(storage->GetInt(ImGui::GetID("JitterPreviewFrame"), 0));
    state.paused = storage->GetBool(ImGui::GetID("JitterPreviewPaused"), false);
    return state;
}

void store_jitter_preview_state(const JitterPreviewState& state)
{
    ImGuiStorage* storage = ImGui::GetStateStorage();
    storage->SetFloat(ImGui::GetID("JitterPreviewFrequency"), state.frequency);
    storage->SetFloat(ImGui::GetID("JitterPreviewAccumulator"), state.accumulator);
    storage->SetInt(ImGui::GetID("JitterPreviewFrame"), static_cast<int>(state.frame_index));
    storage->SetBool(ImGui::GetID("JitterPreviewPaused"), state.paused);
}

void advance_jitter_preview(JitterPreviewState& state)
{
    if (state.paused)
        return;

    state.accumulator += ImGui::GetIO().DeltaTime * state.frequency;
    const uint32_t frames = static_cast<uint32_t>(state.accumulator);
    state.accumulator -= float(frames);
    state.frame_index = (state.frame_index + frames) % jitter_sequence_period;
}

float fractional_part(float value)
{
    return value - std::floor(value);
}

float stratified_jitter_coordinate(float phase, float sequence, uint32_t octant_coordinate, uint32_t local_index)
{
    const uint32_t spatial_mask = static_cast<uint32_t>(phase * 2.0f);
    const uint32_t coordinate = octant_coordinate ^ spatial_mask;
    const float local_phase = fractional_part(phase * 2.0f);
    const float local_noise = fractional_part(local_phase + float(local_index) * sequence);
    return (float(coordinate) + local_noise) * 0.5f;
}

float effective_blend_factor(const omega::VolumetricTemporalSettings& temporal)
{
    return temporal.enabled ? std::clamp(temporal.blend_factor, 0.0f, 1.0f) : 1.0f;
}

float relative_temporal_sample_weight(uint32_t age, float blend_factor)
{
    if (age == 0u)
        return 1.0f;

    return std::pow(1.0f - blend_factor, float(age));
}

float temporal_sample_weight(uint32_t age, float blend_factor)
{
    return blend_factor * relative_temporal_sample_weight(age, blend_factor);
}

JitterSample preview_jitter_sample(uint32_t index, float strength)
{
    // Fixed spatial phases for an illustrative froxel.
    constexpr float phase_x = 0.13f;
    constexpr float phase_y = 0.37f;
    constexpr float phase_z = 0.71f;
    const uint32_t frame = index % jitter_sequence_period;
    const uint32_t block = frame / jitter_octant_count;
    const uint32_t octant = jitter_octant_order[frame % jitter_octant_count];
    const uint32_t octant_x = octant & 1u;
    const uint32_t octant_y = (octant >> 1u) & 1u;
    const uint32_t octant_z = (octant >> 2u) & 1u;
    const uint32_t local_index = block + octant * jitter_octant_block_count;
    const float x = stratified_jitter_coordinate(phase_x, jitter_sequence_x, octant_x, local_index);
    const float y = stratified_jitter_coordinate(phase_y, jitter_sequence_y, octant_y, local_index);
    const float z = stratified_jitter_coordinate(phase_z, jitter_sequence_z, octant_z, local_index);
    return {std::lerp(0.5f, x, strength), std::lerp(0.5f, y, strength), std::lerp(0.5f, z, strength)};
}

uint32_t jitter_octant_coverage(uint32_t frame_index, uint32_t sample_count, float strength)
{
    bool occupied[jitter_octant_count]{};
    uint32_t coverage = 0;
    sample_count = std::min(sample_count, jitter_sequence_period);
    for (uint32_t age = 0; age < sample_count; ++age)
    {
        const uint32_t index = (frame_index + jitter_sequence_period - age) % jitter_sequence_period;
        const JitterSample sample = preview_jitter_sample(index, strength);
        const uint32_t x = sample.x >= 0.5f ? 1u : 0u;
        const uint32_t y = sample.y >= 0.5f ? 1u : 0u;
        const uint32_t z = sample.z >= 0.5f ? 1u : 0u;
        const uint32_t octant = x | (y << 1u) | (z << 2u);
        if (!occupied[octant])
        {
            occupied[octant] = true;
            ++coverage;
        }
    }
    return coverage;
}

void render_jitter_coverage(uint32_t frame_index, float strength)
{
    ImGui::TextUnformatted("Rolling Sample Coverage");
    constexpr uint32_t sample_counts[] = {2, 4, 8, 16};
    if (begin_properties("JitterCoverage"))
    {
        for (uint32_t count : sample_counts)
        {
            ImGui::PushID(static_cast<int>(count));
            const std::string label = std::to_string(count) + " samples";
            property(label.c_str());
            const uint32_t coverage = jitter_octant_coverage(frame_index, count, strength);
            const float fraction = float(coverage) / float(jitter_octant_count);
            const std::string overlay = std::to_string(coverage) + " / " + std::to_string(jitter_octant_count);
            ImGui::ProgressBar(fraction, ImVec2(-1.0f, 0.0f), overlay.c_str());
            ImGui::SetItemTooltip("Number of distinct froxel octants visited by the most recent %u samples. "
                                  "Ignores temporal accumulation weights.",
                                  count);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}

void draw_jitter_projection(ImDrawList* draw, const ImVec2& origin, float size, float strength, uint32_t frame_index,
                            bool depth_projection, const omega::VolumetricTemporalSettings& temporal)
{
    const ImVec2 end(origin.x + size, origin.y + size);
    const ImU32 border = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32 grid = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.25f);
    const ImU32 current_color = ImGui::GetColorU32(jitter_current_color);
    const float blend_factor = effective_blend_factor(temporal);
    draw->AddRectFilled(origin, end, ImGui::GetColorU32(ImGuiCol_FrameBg), 3.0f);
    draw->AddLine(ImVec2(origin.x + size * 0.5f, origin.y), ImVec2(origin.x + size * 0.5f, end.y), grid);
    draw->AddLine(ImVec2(origin.x, origin.y + size * 0.5f), ImVec2(end.x, origin.y + size * 0.5f), grid);
    const float inset = (1.0f - strength) * size * 0.5f;
    draw->AddRect(ImVec2(origin.x + inset, origin.y + inset), ImVec2(end.x - inset, end.y - inset),
                  ImGui::GetColorU32(ImGuiCol_SliderGrabActive, 0.5f));
    const auto project = [&](const JitterSample& sample)
    {
        const float vertical = depth_projection ? sample.z : sample.y;
        return ImVec2(origin.x + sample.x * size, origin.y + vertical * size);
    };

    draw->PushClipRect(origin, end, true);
    if (temporal.enabled && blend_factor > 0.0f && blend_factor < 1.0f)
    {
        for (uint32_t age = jitter_sequence_period - 1u; age > 0u; --age)
        {
            const float weight = relative_temporal_sample_weight(age, blend_factor);
            if (weight < jitter_min_sample_opacity)
                continue;

            const uint32_t sample_index = (frame_index + jitter_sequence_period - age) % jitter_sequence_period;
            const JitterSample sample = preview_jitter_sample(sample_index, strength);
            draw->AddCircleFilled(project(sample), 2.5f, ImGui::GetColorU32(ImGuiCol_SliderGrabActive, weight));
        }
    }
    const JitterSample current = preview_jitter_sample(frame_index, strength);
    const ImVec2 position = project(current);
    draw->AddCircleFilled(position, 3.5f, current_color);
    draw->AddCircle(position, 6.5f, current_color, 16, 1.5f);
    draw->PopClipRect();
    draw->AddRect(origin, end, border, 3.0f);
}

void render_jitter_sample_weights(const omega::VolumetricTemporalSettings& temporal)
{
    const float blend_factor = effective_blend_factor(temporal);
    ImGui::TextUnformatted("Temporal Sample Weights");
    if (blend_factor <= 0.0f)
    {
        ImGui::TextDisabled("History frozen. New samples have zero weight.");
        return;
    }

    constexpr uint32_t preview_frames = 64;
    const PlotArea plot = begin_plot("##TemporalSampleWeights", 100.0f);
    const ImU32 current_color = ImGui::GetColorU32(jitter_current_color);
    const ImU32 history_color = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);
    const float bar_width = 1.0f / float(preview_frames);
    plot.draw->PushClipRect(plot.min, plot.max, true);
    for (uint32_t age = 0; age < preview_frames; ++age)
    {
        const float weight = relative_temporal_sample_weight(age, blend_factor);
        const float x0 = float(age) * bar_width;
        const float x1 = x0 + bar_width;
        ImVec2 min = plot.point(x0, weight);
        ImVec2 max = plot.point(x1, 0.0f);
        max.x = std::max(min.x, max.x - 1.0f);
        plot.draw->AddRectFilled(min, max, age == 0u ? current_color : history_color);
    }
    plot.draw->PopClipRect();
    draw_plot_axes(plot, 0.0f, float(preview_frames), 0.0f, 1.0f);
    if (plot.hovered)
    {
        const uint32_t age =
            std::min(static_cast<uint32_t>(plot.mouse_fraction() * preview_frames), preview_frames - 1u);
        const float weight = temporal_sample_weight(age, blend_factor);
        const float relative_weight = relative_temporal_sample_weight(age, blend_factor);
        ImGui::BeginTooltip();
        ImGui::Text("Sample age: %u frames", age);
        ImGui::Separator();
        ImGui::Text("Contribution: %.4f%%", weight * 100.0f);
        ImGui::Text("Relative weight: %.2f%%", relative_weight * 100.0f);
        ImGui::EndTooltip();
    }
    ImGui::TextDisabled("Sample age (frames) / relative weight");
    ImGui::Spacing();
    if (begin_properties("JitterWeightStatistics"))
    {
        property("Current Weight");
        ImGui::Text("%.1f%%", blend_factor * 100.0f);
        property("History Weight");
        ImGui::Text("%.1f%%", (1.0f - blend_factor) * 100.0f);
        property("Effective Samples");
        ImGui::Text("%.1f (ideal)", (2.0f - blend_factor) / blend_factor);
        property("99% Weight Range");
        const double frames =
            blend_factor >= 1.0f ? 1.0 : std::ceil(std::log(0.01) / std::log1p(-double(blend_factor)));
        ImGui::Text("%.0f frames", frames);
        ImGui::EndTable();
    }
}

void render_jitter_distribution(float strength, const omega::VolumetricTemporalSettings& temporal)
{
    ImGui::SeparatorText("Sub-froxel Sampling");
    JitterPreviewState state = load_jitter_preview_state();
    if (begin_properties("JitterPreviewProperties"))
    {
        property("Preview Frequency");
        ImGui::SliderFloat("##PreviewFrequency", &state.frequency, jitter_min_frequency, jitter_max_frequency,
                           "%.0f Hz", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Number of temporal samples displayed per second. Only affects the editor preview.");
        ImGui::EndTable();
    }
    if (ImGui::Button(state.paused ? "Resume" : "Pause"))
        state.paused = !state.paused;
    ImGui::SameLine();
    ImGui::BeginDisabled(!state.paused);
    if (ImGui::Button("Step"))
    {
        state.frame_index = (state.frame_index + 1u) % jitter_sequence_period;
        state.accumulator = 0.0f;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Reset"))
    {
        state.frame_index = 0;
        state.accumulator = 0.0f;
    }
    else
    {
        advance_jitter_preview(state);
    }
    store_jitter_preview_state(state);
    ImGui::Spacing();

    const float width = ImGui::GetContentRegionAvail().x;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float size = std::min(150.0f, (width - spacing) * 0.5f);
    if (size <= 0.0f)
        return;

    const float total_width = size * 2.0f + spacing;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float offset = std::max(0.0f, (width - total_width) * 0.5f);
    const ImVec2 xy_origin(origin.x + offset, origin.y);
    const ImVec2 xz_origin(xy_origin.x + size + spacing, origin.y);
    const float label_height = ImGui::GetTextLineHeightWithSpacing();
    ImGui::InvisibleButton("##JitterDistribution", ImVec2(width, size + label_height));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw_jitter_projection(draw, xy_origin, size, strength, state.frame_index, false, temporal);
    draw_jitter_projection(draw, xz_origin, size, strength, state.frame_index, true, temporal);
    const ImU32 text_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImVec2 xy_label = ImGui::CalcTextSize("XY");
    const ImVec2 xz_label = ImGui::CalcTextSize("XZ");
    draw->AddText(ImVec2(xy_origin.x + (size - xy_label.x) * 0.5f, origin.y + size + 2.0f), text_color, "XY");
    draw->AddText(ImVec2(xz_origin.x + (size - xz_label.x) * 0.5f, origin.y + size + 2.0f), text_color, "XZ");
    ImGui::SetItemTooltip("Animated stratified R3 temporal sequence. Every eight consecutive samples visit all eight "
                          "strata before jitter scaling (apart from floating-point boundary cases). "
                          "Historical sample opacity represents its relative contribution to temporal accumulation.");
    ImGui::TextColored(jitter_current_color, "Current sample");
    if (temporal.enabled && temporal.blend_factor > 0.0f && temporal.blend_factor < 1.0f)
    {
        ImGui::SameLine();
        ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_SliderGrabActive), "History");
    }
    ImGui::Spacing();
    const JitterSample current = preview_jitter_sample(state.frame_index, strength);
    if (begin_properties("JitterStatistics"))
    {
        property("Sequence Frame");
        ImGui::Text("%03u / %03u", state.frame_index, jitter_sequence_period - 1u);
        property("Sample Position");
        ImGui::Text("%.3f / %.3f / %.3f", current.x, current.y, current.z);
        property("Sample Offset");
        ImGui::Text("%+.3f / %+.3f / %+.3f", current.x - 0.5f, current.y - 0.5f, current.z - 0.5f);
        property("Accumulation");
        if (temporal.enabled)
            ImGui::TextUnformatted("Enabled");
        else
            ImGui::TextDisabled("Disabled");
        ImGui::EndTable();
    }
    ImGui::Spacing();
    render_jitter_coverage(state.frame_index, strength);
    ImGui::Spacing();
    render_jitter_sample_weights(temporal);
}

void edit_volumetric_sampling(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Sampling", section_flags))
        return;

    auto settings = fog.settings().sampling;
    bool changed = false;
    if (begin_properties("SamplingProperties"))
    {
        property("Jitter Strength");
        changed |= ImGui::SliderFloat("##JitterStrength", &settings.jitter_strength, 0.0f, 1.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Controls spatiotemporal sampling within each froxel. Zero samples the froxel center, "
                              "while one allows sampling throughout the entire froxel.");
        ImGui::EndTable();
    }
    ImGui::Spacing();
    if (begin_properties("SamplingInformation"))
    {
        property("Spatial Noise");
        ImGui::TextUnformatted("3D IGN");
        property("Temporal Sequence");
        ImGui::TextUnformatted("Stratified R3");
        property("Spatial Strata");
        ImGui::TextUnformatted("2 x 2 x 2");
        property("Coverage Window");
        ImGui::Text("%u frames", jitter_octant_count);
        property("Samples per Octant");
        ImGui::Text("%u", jitter_octant_block_count);
        property("Sequence Period");
        ImGui::Text("%u frames", jitter_sequence_period);
        ImGui::EndTable();
    }
    ImGui::Spacing();
    render_jitter_distribution(settings.jitter_strength, fog.settings().temporal);
    if (changed)
        fog.set_sampling(settings);
    ImGui::TreePop();
}

// Temporal accumulation

float temporal_response(float blend_factor, float frames)
{
    if (frames <= 0.0f)
        return 0.0f;

    return 1.0f - std::pow(1.0f - blend_factor, frames);
}

void render_temporal_response(const omega::VolumetricTemporalSettings& settings)
{
    const float blend_factor = effective_blend_factor(settings);
    const float history_weight = 1.0f - blend_factor;
    ImGui::TextUnformatted("Accumulation Weights");
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float height = ImGui::GetFrameHeight() * 0.5f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 end(origin.x + width, origin.y + height);
    ImGui::InvisibleButton("##AccumulationWeights", ImVec2(width, height));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, end, ImGui::GetColorU32(ImGuiCol_FrameBg), 3.0f);
    draw->AddRectFilled(origin, ImVec2(origin.x + width * blend_factor, end.y),
                        ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
    draw->AddRect(origin, end, ImGui::GetColorU32(ImGuiCol_Border), 3.0f);
    ImGui::TextDisabled("Current: %.1f%%", blend_factor * 100.0f);
    ImGui::SameLine();
    ImGui::TextDisabled("History: %.1f%%", history_weight * 100.0f);
    ImGui::Spacing();
    ImGui::TextUnformatted("Temporal Response");
    const PlotArea plot = begin_plot("##TemporalResponse", 140.0f);
    const auto evaluate = [&](float t) { return temporal_response(blend_factor, t * float(temporal_preview_frames)); };
    draw_plot_curve(plot, evaluate, ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
    draw_plot_axes(plot, 0.0f, float(temporal_preview_frames), 0.0f, 1.0f);
    plot.draw->AddLine(plot.point(0.0f, 0.9f), plot.point(1.0f, 0.9f),
                       ImGui::GetColorU32(ImGuiCol_PlotHistogram, 0.7f));
    if (plot.hovered)
    {
        const float fraction = plot.mouse_fraction();
        const float frames = std::round(fraction * float(temporal_preview_frames));
        const float response = temporal_response(blend_factor, frames);
        draw_plot_cursor(plot, frames / float(temporal_preview_frames), response);
        ImGui::BeginTooltip();
        ImGui::Text("Frames: %.0f", frames);
        ImGui::Text("New lighting: %.2f%%", response * 100.0f);
        ImGui::Text("Old lighting: %.2f%%", (1.0f - response) * 100.0f);
        ImGui::EndTooltip();
    }
    ImGui::TextDisabled("Frames / response to a lighting change");
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("R(n) = 1 - (1 - blend)^n");
    ImGui::PopTextWrapPos();
    if (begin_properties("TemporalStatistics"))
    {
        property("90% response");
        if (blend_factor >= 1.0f)
        {
            ImGui::TextUnformatted("1 frame");
        }
        else if (blend_factor > 0.0f)
        {
            const double frames = std::ceil(std::log(0.1) / std::log1p(-double(blend_factor)));
            ImGui::Text("%.0f frames", frames);
        }
        else
        {
            ImGui::TextDisabled("Infinite");
        }
        property("Effective samples");
        if (blend_factor > 0.0f)
        {
            const float effective_samples = (2.0f - blend_factor) / blend_factor;
            ImGui::Text("%.1f (ideal)", effective_samples);
        }
        else
        {
            ImGui::TextDisabled("Undefined");
        }
        ImGui::SetItemTooltip("Ideal steady-state sample count assuming independent samples and perfect reprojection.");
        ImGui::EndTable();
    }
}

void edit_volumetric_temporal(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Temporal Accumulation", section_flags))
        return;

    auto settings = fog.settings().temporal;
    bool changed = false;
    if (begin_properties("TemporalProperties"))
    {
        property("Enabled");
        changed |= ImGui::Checkbox("##TemporalEnabled", &settings.enabled);
        ImGui::BeginDisabled(!settings.enabled);
        property("Blend Factor");
        changed |= ImGui::SliderFloat("##BlendFactor", &settings.blend_factor, 0.01f, 1.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip(
            "Weight of the current jittered sample. Lower values reduce noise but increase temporal lag.");
        ImGui::EndDisabled();
        ImGui::EndTable();
    }
    if (changed)
        fog.set_temporal(settings);
    ImGui::Spacing();
    render_temporal_response(settings);
    ImGui::Spacing();
    ImGui::SeparatorText("History");
    if (begin_properties("HistoryProperties"))
    {
        property("Status");
        if (!fog.settings().temporal.enabled)
        {
            ImGui::TextDisabled("Disabled");
        }
        else if (fog.history_valid())
        {
            ImGui::TextColored(ImVec4(0.45f, 0.75f, 0.55f, 1.0f), "Valid");
        }
        else
        {
            ImGui::TextColored(ImVec4(0.90f, 0.65f, 0.35f, 1.0f), "Invalid");
        }
        ImGui::SetItemTooltip("Whether previous-frame history is available. "
                              "Individual froxels may still reject their history during reprojection.");
        property("Reset");
        if (ImGui::Button("Reset History", ImVec2(-1.0f, 0.0f)))
            fog.invalidate_history();
        ImGui::SetItemTooltip(
            "Discard accumulated scattering history. The next injection pass will use only the current sample.");
        ImGui::EndTable();
    }
    ImGui::TreePop();
}

// Spatial filtering

constexpr uint32_t spatial_kernel_size = 3;
constexpr float spatial_filter_radius = 0.5f;

struct SpatialFilterKernel
{
    std::array<std::array<float, spatial_kernel_size>, 3> weights{};

    float weight(uint32_t x, uint32_t y, uint32_t z) const
    {
        return weights[0][x] * weights[1][y] * weights[2][z];
    }

    float center_weight() const
    {
        return weight(1u, 1u, 1u);
    }

    float neighbor_weight() const
    {
        return 1.0f - center_weight();
    }

    float radius(uint32_t axis) const
    {
        return weights[axis][0] + weights[axis][2];
    }

    uint32_t active_texels() const
    {
        uint32_t count = 1;
        for (uint32_t axis = 0; axis < 3; ++axis)
            count *= radius(axis) > 0.0f ? 3u : 1u;

        return count;
    }
};

SpatialFilterKernel make_spatial_filter_kernel(const omega::VolumetricSpatialFilterSettings& settings)
{
    const float strength = std::clamp(settings.strength, 0.0f, 1.0f);
    const float axis_scale[] = {settings.axis_scale.x, settings.axis_scale.y, settings.axis_scale.z};
    SpatialFilterKernel result{};
    for (uint32_t axis = 0; axis < 3; ++axis)
    {
        const float radius = spatial_filter_radius * strength * std::clamp(axis_scale[axis], 0.0f, 1.0f);
        result.weights[axis] = {radius * 0.5f, 1.0f - radius, radius * 0.5f};
    }
    return result;
}

void render_spatial_filter_kernel(const SpatialFilterKernel& kernel)
{
    ImGui::SeparatorText("Spatial Kernel");
    const float width = ImGui::GetContentRegionAvail().x;
    const float font_size = ImGui::GetFontSize();
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    if (width <= 0.0f)
        return;

    constexpr uint32_t plane_count = spatial_kernel_size;
    const uint32_t columns = width >= font_size * 18.0f ? plane_count : 1u;
    const uint32_t rows = (plane_count + columns - 1u) / columns;
    const float cell_size =
        std::min(font_size * 3.0f, (width - spacing * float(columns - 1u)) / float(columns * spatial_kernel_size));
    if (cell_size <= 2.0f)
        return;

    const float plane_size = cell_size * float(spatial_kernel_size);
    const float label_height = ImGui::GetTextLineHeightWithSpacing();
    const float row_height = label_height + plane_size;
    const float total_width = plane_size * float(columns) + spacing * float(columns - 1u);
    const float total_height = row_height * float(rows) + spacing * float(rows - 1u);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float horizontal_offset = std::max(0.0f, (width - total_width) * 0.5f);
    ImGui::InvisibleButton("##SpatialKernel", ImVec2(width, total_height));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const bool hovered = ImGui::IsItemHovered();
    const ImVec4 background = ImGui::GetStyleColorVec4(ImGuiCol_FrameBg);
    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_SliderGrabActive);
    const ImU32 border = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32 label_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32 center_border = ImGui::GetColorU32(ImGuiCol_Text);
    const float peak_weight = kernel.center_weight();
    const char* labels[] = {"Z - 1", "Z", "Z + 1"};
    int hovered_x = -1;
    int hovered_y = -1;
    int hovered_z = -1;
    for (uint32_t z = 0; z < plane_count; ++z)
    {
        const uint32_t column = z % columns;
        const uint32_t row = z / columns;
        const ImVec2 plane_origin{origin.x + horizontal_offset + float(column) * (plane_size + spacing),
                                  origin.y + float(row) * (row_height + spacing)};
        const ImVec2 label_size = ImGui::CalcTextSize(labels[z]);
        draw->AddText(ImVec2(plane_origin.x + (plane_size - label_size.x) * 0.5f, plane_origin.y), label_color,
                      labels[z]);
        const ImVec2 grid_origin(plane_origin.x, plane_origin.y + label_height);
        for (uint32_t y = 0; y < spatial_kernel_size; ++y)
        {
            for (uint32_t x = 0; x < spatial_kernel_size; ++x)
            {
                const float weight = kernel.weight(x, y, z);
                const float intensity = std::sqrt(std::clamp(weight / peak_weight, 0.0f, 1.0f));
                const ImVec4 color{std::lerp(background.x, accent.x, intensity),
                                   std::lerp(background.y, accent.y, intensity),
                                   std::lerp(background.z, accent.z, intensity), 1.0f};
                const ImVec2 min{grid_origin.x + float(x) * cell_size + 1.0f,
                                 grid_origin.y + float(y) * cell_size + 1.0f};
                const ImVec2 max{grid_origin.x + float(x + 1u) * cell_size - 1.0f,
                                 grid_origin.y + float(y + 1u) * cell_size - 1.0f};
                draw->AddRectFilled(min, max, ImGui::GetColorU32(color), 3.0f);
                const bool center = x == 1u && y == 1u && z == 1u;
                draw->AddRect(min, max, center ? center_border : border, 3.0f, ImDrawFlags_None, center ? 1.5f : 1.0f);
                const float luminance = color.x * 0.2126f + color.y * 0.7152f + color.z * 0.0722f;
                const ImU32 text_color = luminance > 0.5f ? IM_COL32(20, 20, 20, 255) : IM_COL32(235, 235, 235, 255);
                char text[32]{};
                std::snprintf(text, sizeof(text), "%.1f", weight * 100.0f);
                const ImVec2 text_size = ImGui::CalcTextSize(text);
                if (text_size.x <= max.x - min.x - 4.0f && text_size.y <= max.y - min.y)
                {
                    const ImVec2 text_position{(min.x + max.x - text_size.x) * 0.5f,
                                               (min.y + max.y - text_size.y) * 0.5f};
                    draw->AddText(text_position, text_color, text);
                }
                if (hovered && ImGui::IsMouseHoveringRect(min, max))
                {
                    hovered_x = static_cast<int>(x);
                    hovered_y = static_cast<int>(y);
                    hovered_z = static_cast<int>(z);
                    draw->AddRect(min, max, center_border, 3.0f, ImDrawFlags_None, 2.0f);
                }
            }
        }
    }
    if (hovered_x >= 0)
    {
        const float weight = kernel.weight(static_cast<uint32_t>(hovered_x), static_cast<uint32_t>(hovered_y),
                                           static_cast<uint32_t>(hovered_z));
        ImGui::BeginTooltip();
        ImGui::Text("Froxel offset: (%+d, %+d, %+d)", hovered_x - 1, hovered_y - 1, hovered_z - 1);
        ImGui::Separator();
        ImGui::Text("Weight: %.6f", weight);
        ImGui::Text("Contribution: %.4f%%", weight * 100.0f);
        ImGui::Text("Relative to center: %.2f%%", weight / peak_weight * 100.0f);
        ImGui::EndTooltip();
    }
    ImGui::TextDisabled("Normalized kernel weights (%%)");
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("K(x, y, z) = Kx(x) * Ky(y) * Kz(z)");
    ImGui::PopTextWrapPos();
}

void render_spatial_filter_weights(const SpatialFilterKernel& kernel)
{
    ImGui::SeparatorText("Weight Distribution");
    const float center_weight = kernel.center_weight();
    const float neighbor_weight = kernel.neighbor_weight();
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float height = ImGui::GetFrameHeight() * 0.5f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 end(origin.x + width, origin.y + height);
    ImGui::InvisibleButton("##SpatialFilterWeights", ImVec2(width, height));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 center_color = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);
    const ImU32 neighbor_color = ImGui::GetColorU32(ImGuiCol_Header);
    const float split = origin.x + width * center_weight;
    draw->AddRectFilled(origin, end, neighbor_color, 3.0f);
    draw->AddRectFilled(origin, ImVec2(split, end.y), center_color);
    draw->AddRect(origin, end, ImGui::GetColorU32(ImGuiCol_Border), 3.0f);
    if (ImGui::IsItemHovered())
    {
        const bool center = ImGui::GetMousePos().x < split;
        ImGui::BeginTooltip();
        if (center)
        {
            ImGui::TextUnformatted("Central froxel");
            ImGui::Text("Contribution: %.2f%%", center_weight * 100.0f);
        }
        else
        {
            ImGui::TextUnformatted("Neighboring froxels");
            ImGui::Text("Combined contribution: %.2f%%", neighbor_weight * 100.0f);
        }
        ImGui::EndTooltip();
    }
    if (begin_properties("SpatialWeightStatistics"))
    {
        property("Center");
        ImGui::Text("%.2f%%", center_weight * 100.0f);
        property("Neighbors");
        ImGui::Text("%.2f%%", neighbor_weight * 100.0f);
        ImGui::EndTable();
    }
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("Weights represent interior froxels. At volume boundaries, sampling is clamped to the edge.");
    ImGui::PopTextWrapPos();
}

void render_spatial_filter_statistics(const SpatialFilterKernel& kernel)
{
    ImGui::SeparatorText("Filter Properties");
    if (begin_properties("SpatialFilterStatistics"))
    {
        property("Sampling Offset");
        ImGui::Text("%.3f / %.3f / %.3f", kernel.radius(0), kernel.radius(1), kernel.radius(2));
        ImGui::SetItemTooltip("XYZ offsets in texels used by the eight trilinear samples.");
        property("Axis Std. Deviation");
        ImGui::Text("%.3f / %.3f / %.3f", std::sqrt(kernel.radius(0)), std::sqrt(kernel.radius(1)),
                    std::sqrt(kernel.radius(2)));
        ImGui::SetItemTooltip("XYZ kernel standard deviations in texels.");
        property("Active Texels");
        ImGui::Text("%u / 27", kernel.active_texels());
        property("Filtered Channels");
        ImGui::TextUnformatted("RGBA");
        ImGui::SetItemTooltip("RGB stores the scattering source term. Alpha stores the extinction coefficient.");
        property("History Feedback");
        ImGui::TextUnformatted("None");
        ImGui::SetItemTooltip("Spatial filtering is applied during integration. The temporally accumulated scattering "
                              "history remains unchanged.");
        ImGui::EndTable();
    }
    ImGui::Spacing();
    ImGui::TextUnformatted("One-dimensional Kernels");
    if (ImGui::BeginTable("SpatialAxisWeights", 4, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings))
    {
        ImGui::TableSetupColumn("Axis");
        ImGui::TableSetupColumn("Previous");
        ImGui::TableSetupColumn("Center");
        ImGui::TableSetupColumn("Next");
        ImGui::TableHeadersRow();
        const char* axes[] = {"X", "Y", "Z"};
        for (uint32_t axis = 0; axis < 3; ++axis)
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(axes[axis]);
            for (uint32_t i = 0; i < spatial_kernel_size; ++i)
            {
                ImGui::TableSetColumnIndex(static_cast<int>(i + 1u));
                ImGui::Text("%.4f", kernel.weights[axis][i]);
            }
        }
        ImGui::EndTable();
    }
}

void edit_volumetric_spatial_filter(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Spatial Filtering", section_flags))
        return;

    auto settings = fog.settings().spatial_filter;
    bool changed = false;
    if (begin_properties("SpatialFilterProperties"))
    {
        property("Filter Strength");
        changed |= ImGui::SliderFloat("##SpatialFilterStrength", &settings.strength, 0.0f, 1.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Controls the spatial smoothing applied during integration. "
                              "Zero disables filtering; one applies the full kernel on axes with a scale of one.");
        property("X Scale");
        changed |= ImGui::SliderFloat("##SpatialFilterX", &settings.axis_scale.x, 0.0f, 1.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Horizontal filter strength multiplier.");
        property("Y Scale");
        changed |= ImGui::SliderFloat("##SpatialFilterY", &settings.axis_scale.y, 0.0f, 1.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Vertical filter strength multiplier.");
        property("Z Scale");
        changed |= ImGui::SliderFloat("##SpatialFilterZ", &settings.axis_scale.z, 0.0f, 1.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Depth filter strength multiplier. Lower values preserve depth-axis detail.");
        property("Filter Type");
        ImGui::TextUnformatted("Separable binomial");
        property("Kernel Dimensions");
        ImGui::TextUnformatted("3 x 3 x 3");
        property("Texture Samples");
        if (make_spatial_filter_kernel(settings).active_texels() > 1u)
            ImGui::TextUnformatted("8 trilinear samples");
        else
            ImGui::TextDisabled("1 texel load");
        ImGui::SetItemTooltip(
            "Hardware trilinear filtering evaluates the effective kernel using eight sampling operations. "
            "If every axis is disabled, only one texel is loaded.");
        ImGui::EndTable();
    }
    if (changed)
        fog.set_spatial_filter(settings);
    const SpatialFilterKernel kernel = make_spatial_filter_kernel(settings);
    ImGui::Spacing();
    render_spatial_filter_kernel(kernel);
    ImGui::Spacing();
    render_spatial_filter_weights(kernel);
    ImGui::Spacing();
    render_spatial_filter_statistics(kernel);
    ImGui::TreePop();
}

// Statistics

constexpr uint64_t froxel_texel_size = 8; // RGBA16_FLOAT
constexpr uint64_t scattering_volume_count = 2;
constexpr uint64_t integrated_volume_count = 1;
constexpr double bytes_per_mib = 1024.0 * 1024.0;

struct VolumeStatistics
{
    uint64_t column_count = 0;
    uint64_t froxel_count = 0;
    uint64_t volume_size = 0;
    uint64_t scattering_size = 0;
    uint64_t integration_size = 0;

    uint64_t total_size() const
    {
        return scattering_size + integration_size;
    }
};

VolumeStatistics make_volume_statistics(const omega::VolumetricFogFeature& fog)
{
    const auto& grid = fog.grid_size();
    VolumeStatistics result{};
    result.column_count = uint64_t(grid.width) * grid.height;
    result.froxel_count = result.column_count * grid.depth;
    result.volume_size = result.froxel_count * froxel_texel_size;
    result.scattering_size = result.volume_size * scattering_volume_count;
    result.integration_size = result.volume_size * integrated_volume_count;
    return result;
}

void render_volume_memory(uint64_t scattering_size, uint64_t integration_size)
{
    const uint64_t total_size = scattering_size + integration_size;
    if (total_size == 0)
        return;

    const float scattering_fraction = float(double(scattering_size) / double(total_size));
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float height = ImGui::GetFrameHeight();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 end(origin.x + width, origin.y + height);
    ImGui::InvisibleButton("##VolumeMemory", ImVec2(width, height));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 scattering_color = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);
    const ImU32 integration_color = ImGui::GetColorU32(ImGuiCol_PlotHistogram);
    const float split = origin.x + width * scattering_fraction;
    draw->AddRectFilled(origin, ImVec2(split, end.y), scattering_color);
    draw->AddRectFilled(ImVec2(split, origin.y), end, integration_color);
    draw->AddRect(origin, end, ImGui::GetColorU32(ImGuiCol_Border), 3.0f);
    if (ImGui::IsItemHovered())
    {
        const bool scattering = ImGui::GetMousePos().x < split;
        ImGui::BeginTooltip();
        if (scattering)
        {
            ImGui::TextUnformatted("Scattering volumes");
            ImGui::Text("%.2f MiB", double(scattering_size) / bytes_per_mib);
            ImGui::Text("%llu textures", static_cast<unsigned long long>(scattering_volume_count));
        }
        else
        {
            ImGui::TextUnformatted("Integrated volume");
            ImGui::Text("%.2f MiB", double(integration_size) / bytes_per_mib);
        }
        ImGui::EndTooltip();
    }
    ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_SliderGrabActive), "Scattering");
    ImGui::SameLine();
    ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram), "Integration");
}

void render_volumetric_statistics(const omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Statistics", section_flags))
        return;

    const auto& grid = fog.grid_size();
    const VolumeStatistics stats = make_volume_statistics(fog);
    if (stats.froxel_count == 0)
    {
        ImGui::TextDisabled("Froxel grid not allocated.");
        ImGui::TreePop();
        return;
    }
    ImGui::SeparatorText("Allocated Grid");
    if (begin_properties("GridStatistics"))
    {
        property("Dimensions");
        ImGui::Text("%u x %u x %u", grid.width, grid.height, grid.depth);
        property("Froxel Count");
        ImGui::Text("%llu", static_cast<unsigned long long>(stats.froxel_count));
        property("Columns");
        ImGui::Text("%llu", static_cast<unsigned long long>(stats.column_count));
        property("Format");
        ImGui::TextUnformatted("RGBA16_FLOAT");
        property("Texel Size");
        ImGui::Text("%llu bytes", static_cast<unsigned long long>(froxel_texel_size));
        ImGui::EndTable();
    }
    ImGui::Spacing();
    ImGui::SeparatorText("Volume Memory");
    if (begin_properties("MemoryStatistics"))
    {
        property("Single Volume");
        ImGui::Text("%.2f MiB", double(stats.volume_size) / bytes_per_mib);
        property("Scattering");
        ImGui::Text("%.2f MiB", double(stats.scattering_size) / bytes_per_mib);
        property("Integration");
        ImGui::Text("%.2f MiB", double(stats.integration_size) / bytes_per_mib);
        property("Total");
        ImGui::Text("%.2f MiB", double(stats.total_size()) / bytes_per_mib);
        ImGui::SetItemTooltip(
            "Estimated uncompressed texture payload size. Excludes GPU allocation alignment, padding, "
            "history data buffers and the full-resolution composition output.");
        ImGui::EndTable();
    }
    render_volume_memory(stats.scattering_size, stats.integration_size);
    ImGui::TreePop();
}

void render_volumetric_overview(const omega::VolumetricFogFeature& fog)
{
    const auto& grid = fog.grid_size();
    const VolumeStatistics stats = make_volume_statistics(fog);
    constexpr ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings;
    if (ImGui::BeginTable("VolumetricOverview", 2, flags))
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextDisabled("Froxel Grid");
        ImGui::Text("%u x %u x %u", grid.width, grid.height, grid.depth);
        ImGui::TableSetColumnIndex(1);
        ImGui::TextDisabled("Volume Memory");
        ImGui::Text("%.2f MiB", double(stats.total_size()) / bytes_per_mib);
        ImGui::EndTable();
    }
}

} // namespace

namespace omega_editor
{

void edit_volumetric_fog(omega::VolumetricFogFeature& fog)
{
    ImGui::PushID(&fog);

    render_volumetric_overview(fog);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    edit_froxel_grid(fog);

    ImGui::Spacing();

    edit_volumetric_medium(fog);

    ImGui::Spacing();

    edit_volumetric_lighting(fog);

    ImGui::Spacing();

    edit_volumetric_sampling(fog);

    ImGui::Spacing();

    edit_volumetric_temporal(fog);

    ImGui::Spacing();

    edit_volumetric_spatial_filter(fog);

    ImGui::Spacing();

    render_volumetric_statistics(fog);

    ImGui::PopID();
}

} // namespace omega_editor