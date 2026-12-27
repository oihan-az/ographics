#include <omega_volumetric_fog/features/volumetric/volumetric_fog_feature.hpp>
#include <omega_volumetric_fog_editor/render_feature_editor/editors/volumetric_fog_editor.hpp>

#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/ui/visualization_colors.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/plot.hpp>
#include <omega_editor/widgets/progress_bar.hpp>
#include <omega_editor/widgets/split_bar.hpp>
#include <omega_editor/widgets/range_editor.hpp>
#include <omega_editor/widgets/resolution_editor.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>
#include <omega_editor/widgets/segmented_control.hpp>
#include <omega_editor/widgets/vector_editor.hpp>
#include <omega_editor/widgets/icon_button.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace
{

using namespace omega_editor::widgets;

constexpr float pi = 3.14159265359f;

// Froxel distribution
constexpr ImVec4 depth_color = omega_editor::visualization_colors::blue;

// Volumetric medium
constexpr ImVec4 transmittance_color = omega_editor::visualization_colors::cyan;
constexpr ImVec4 density_color = omega_editor::visualization_colors::blue;
constexpr ImVec4 phase_color = omega_editor::visualization_colors::violet;
constexpr ImVec4 attenuation_color = omega_editor::visualization_colors::blue;

// Reference values
constexpr ImVec4 reference_color = omega_editor::visualization_colors::neutral;

// Temporal accumulation
constexpr ImVec4 current_sample_color = omega_editor::visualization_colors::orange;
constexpr ImVec4 history_sample_color = omega_editor::visualization_colors::blue;

// Spatial filtering
constexpr ImVec4 kernel_color = omega_editor::visualization_colors::cyan;
constexpr ImVec4 neighbor_color = omega_editor::visualization_colors::violet;

// Resource visualization
constexpr ImVec4 integrated_volume_color = omega_editor::visualization_colors::teal;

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

    double depth(double t) const { return std::lerp(near_depth, far_depth, fraction(t)); }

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
    const ImU32 fill_a = omega_editor::visualization_colors::u32(depth_color, 0.12f);
    const ImU32 fill_b = omega_editor::visualization_colors::u32(depth_color, 0.25f);
    const ImU32 boundary_color = omega_editor::visualization_colors::u32(depth_color, 0.75f);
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
            plot.draw->AddRectFilled(min, max, omega_editor::visualization_colors::u32(depth_color, 0.45f));

        // Avoid drawing multiple boundaries into the same pixel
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
    const uint32_t slice =
        std::min(static_cast<uint32_t>(distribution.inverse(hovered_depth) * slice_count), slice_count - 1u);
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
    plot.draw->AddLine(plot.point(0.0f, 0.0f), plot.point(1.0f, 1.0f),
                       omega_editor::visualization_colors::u32(reference_color, 0.5f));
    draw_plot_curve(
        plot, [&distribution](float t) { return distribution.fraction(t); },
        omega_editor::visualization_colors::u32(depth_color));
    draw_plot_axes(plot, 0.0f, float(settings.depth_slices), float(distribution.near_depth),
                   float(distribution.far_depth));

    if (plot.hovered)
    {
        const float t = plot.mouse_fraction();
        draw_plot_cursor(plot, t, float(distribution.fraction(t)),
                         omega_editor::visualization_colors::u32(depth_color));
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
    const double last_slice =
        distribution.far_depth - distribution.depth(double(settings.depth_slices - 1u) / settings.depth_slices);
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

    progress_bar(float(near_fraction), depth_color, ImVec2(-1.0f, 0.0f), "");
    ImGui::SetItemTooltip("Fraction of the depth grid allocated to the near half of the volumetric range.");
}

bool edit_depth_slices(uint32_t& depth_slices, uint32_t& preview_slices)
{
    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID value_id = ImGui::GetID("DepthSlicesValue");
    const ImGuiID editing_id = ImGui::GetID("DepthSlicesEditing");
    const bool was_editing = storage->GetBool(editing_id, false);
    int value =
        was_editing ? storage->GetInt(value_id, static_cast<int>(depth_slices)) : static_cast<int>(depth_slices);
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

bool edit_froxel_grid(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Froxel Grid", section_flags))
        return false;

    auto settings = fog.settings().grid;
    bool changed = false;
    uint32_t preview_slices = settings.depth_slices;

    if (begin_properties("GridProperties"))
    {
        property("Tile Size");

        changed |= edit_resolution("##TileSize", settings.tile_size, 4u, 64u);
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
        ImGui::TextColored(omega_editor::semantic_colors::information, "Previewing %u depth slices", preview_slices);
    }
    render_depth_distribution(fog, preview);
    ImGui::TreePop();
    return changed;
}

// Medium
void render_transmittance(const omega::VolumetricMediumSettings& settings, float max_distance)
{
    ImGui::TextUnformatted("Transmittance");
    const PlotArea plot = begin_plot("##Transmittance", 130.0f);
    const auto evaluate = [&](float t)
    {
        return std::exp(-settings.extinction * max_distance * t);
    };
    draw_plot_curve(plot, evaluate, omega_editor::visualization_colors::u32(transmittance_color));
    draw_plot_axes(plot, 0.0f, max_distance, 0.0f, 1.0f);
    if (plot.hovered)
    {
        const float t = plot.mouse_fraction();
        const float transmittance = evaluate(t);
        draw_plot_cursor(plot, t, transmittance, omega_editor::visualization_colors::u32(transmittance_color));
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
    const auto evaluate = [&](float t)
    {
        return height_density(std::lerp(min_height, max_height, t), settings);
    };
    draw_plot_curve(plot, evaluate, omega_editor::visualization_colors::u32(density_color));
    draw_plot_axes(plot, min_height, max_height, 0.0f, 1.0f);
    const float base_fraction = (settings.base_height - min_height) / (max_height - min_height);
    plot.draw->AddLine(plot.point(base_fraction, 0.0f), plot.point(base_fraction, 1.0f),
                       omega_editor::visualization_colors::u32(reference_color, 0.8f));

    if (settings.height_falloff > 0.0f)
    {
        const float half_height = settings.base_height + std::log(2.0f) / settings.height_falloff;
        if (half_height <= max_height)
        {
            const float fraction = (half_height - min_height) / (max_height - min_height);
            plot.draw->AddCircleFilled(plot.point(fraction, 0.5f), 3.5f,
                                       omega_editor::visualization_colors::u32(density_color));
        }
    }
    if (plot.hovered)
    {
        const float t = plot.mouse_fraction();
        const float height = std::lerp(min_height, max_height, t);
        const float density = evaluate(t);
        draw_plot_cursor(plot, t, density, omega_editor::visualization_colors::u32(density_color));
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
    const ImU32 curve_color = omega_editor::visualization_colors::u32(phase_color);
    draw->AddRectFilled(origin, ImVec2(origin.x + width, origin.y + height), ImGui::GetColorU32(ImGuiCol_FrameBg),
                        3.0f);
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

bool edit_volumetric_medium(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Medium", section_flags))
        return false;

    auto settings = fog.settings().medium;
    bool changed = false;
    ImGui::SeparatorText("Optical Properties");
    if (begin_properties("OpticalProperties"))
    {
        property("Extinction");
        changed |= edit_log_float("##Extinction", settings.extinction, 0.0f, 10.0f, "%.4f");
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
        changed |= edit_log_float("##HeightFalloff", settings.height_falloff, 0.0f, 10.0f, "%.4f");
        ImGui::SetItemTooltip("Exponential density falloff above the base height. Zero produces a homogeneous medium.");
        ImGui::EndTable();
    }
    render_height_density(settings, fog.settings().grid.max_distance);
    ImGui::Spacing();
    ImGui::SeparatorText("Scattering");
    if (begin_properties("ScatteringProperties"))
    {
        property("Anisotropy");
        changed |= edit_factor("##Anisotropy", settings.anisotropy, -0.99f, 0.99f, "Backward", "Forward");
        ImGui::SetItemTooltip("Henyey-Greenstein phase function anisotropy. Negative values favor backward scattering, "
                              "zero is isotropic, and positive values favor forward scattering.");
        ImGui::EndTable();
    }
    render_phase_function(settings.anisotropy);
    if (changed)
        fog.set_medium(settings);
    ImGui::TreePop();
    return changed;
}

// Lighting
constexpr int cone_min_samples = 1;
constexpr int cone_max_samples = 5;
constexpr float cone_min_transition_width = 0.01f;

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
    const auto evaluate = [&](float t)
    {
        return punctual_attenuation_retention(t * max_distance, scale);
    };
    plot.draw->AddLine(plot.point(0.0f, 1.0f), plot.point(1.0f, 1.0f),
                       omega_editor::visualization_colors::u32(reference_color, 0.5f));
    draw_plot_curve(plot, evaluate, omega_editor::visualization_colors::u32(attenuation_color));
    draw_plot_axes(plot, 0.0f, max_distance, 0.0f, 100.0f);

    if (scale > 0.0f && scale <= max_distance)
    {
        const float fraction = scale / max_distance;
        plot.draw->AddLine(plot.point(fraction, 0.0f), plot.point(fraction, 1.0f),
                           omega_editor::visualization_colors::u32(reference_color, 0.7f));
        plot.draw->AddCircleFilled(plot.point(fraction, 0.5f), 3.5f,
                                   omega_editor::visualization_colors::u32(attenuation_color));
    }
    if (plot.hovered)
    {
        const float fraction = plot.mouse_fraction();
        const float distance = fraction * max_distance;
        const float retention = evaluate(fraction);
        draw_plot_cursor(plot, fraction, retention, omega_editor::visualization_colors::u32(attenuation_color));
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
    constexpr const char* labels[] = {"1", "2", "3", "4", "5"};

    static_assert(cone_min_samples == 1);
    static_assert(cone_max_samples == 5);

    int selected = std::clamp(static_cast<int>(order), cone_min_samples, cone_max_samples) - cone_min_samples;

    if (!edit_segmented(id, selected, labels))
    {
        return false;
    }

    order = static_cast<uint32_t>(selected + cone_min_samples);

    return true;
}

bool edit_volumetric_lighting(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Lighting", section_flags))
        return false;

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
        property("Filter Transition");

        RangeEditorOptions transition{};

        transition.minimum = 0.0f;
        transition.maximum = std::max(
            {8.0f, settings.spot_cone_filter_end, settings.spot_cone_filter_start + cone_min_transition_width});

        transition.minimum_gap = cone_min_transition_width;

        transition.first_label = "Full Filter";
        transition.second_label = "Disabled";

        transition.first_speed = 0.05f;
        transition.second_speed = 0.05f;

        transition.first_format = "%.2f";
        transition.second_format = "%.2f";

        transition.show_track = true;

        changed |= edit_range("##ConeFilterTransition", settings.spot_cone_filter_start, settings.spot_cone_filter_end,
                              transition);

        ImGui::SetItemTooltip("Full coverage filtering is used below the first ratio.\n"
                              "Filtering fades through the transition interval.\n"
                              "Ordinary point-sampled attenuation is used above it.");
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
    ImGui::TreePop();
    return changed;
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
    // Fixed spatial phases for an illustrative froxel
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
            progress_bar(fraction, history_sample_color, ImVec2(-1.0f, 0.0f), overlay.c_str());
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
    const ImU32 current_color = omega_editor::visualization_colors::u32(current_sample_color);
    const float blend_factor = effective_blend_factor(temporal);
    draw->AddRectFilled(origin, end, ImGui::GetColorU32(ImGuiCol_FrameBg), 3.0f);
    draw->AddLine(ImVec2(origin.x + size * 0.5f, origin.y), ImVec2(origin.x + size * 0.5f, end.y), grid);
    draw->AddLine(ImVec2(origin.x, origin.y + size * 0.5f), ImVec2(end.x, origin.y + size * 0.5f), grid);
    const float inset = (1.0f - strength) * size * 0.5f;
    draw->AddRect(ImVec2(origin.x + inset, origin.y + inset), ImVec2(end.x - inset, end.y - inset),
                  omega_editor::visualization_colors::u32(reference_color, 0.5f));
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
            draw->AddCircleFilled(project(sample), 2.5f,
                                  omega_editor::visualization_colors::u32(history_sample_color, weight));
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
    ImGui::TextUnformatted("Base Temporal Sample Weights");
    if (blend_factor <= 0.0f)
    {
        ImGui::TextDisabled("New samples have zero base weight; clipping may still rectify history.");
        return;
    }

    constexpr uint32_t preview_frames = 64;
    const PlotArea plot = begin_plot("##TemporalSampleWeights", 100.0f);
    const ImU32 current_color = omega_editor::visualization_colors::u32(current_sample_color);
    const ImU32 history_color = omega_editor::visualization_colors::u32(history_sample_color);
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
    ImGui::TextDisabled("Sample age (frames) / relative weight (without clipping)");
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

    if (omega_editor::widgets::reset_button("##ResetJitter", "Reset jitter sequence"))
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
    ImGui::SetItemTooltip(
        "Animated stratified R3 temporal sequence. Every eight consecutive samples visit all eight "
        "strata before jitter scaling (apart from floating-point boundary cases). "
        "Historical sample opacity represents the ideal fixed-blend weight, without history rectification.");
    ImGui::TextColored(current_sample_color, "Current sample");
    if (temporal.enabled && temporal.blend_factor > 0.0f && temporal.blend_factor < 1.0f)
    {
        ImGui::SameLine();
        ImGui::TextColored(history_sample_color, "History");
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

bool edit_volumetric_sampling(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Sampling", section_flags))
        return false;

    auto settings = fog.settings().sampling;
    bool changed = false;
    if (begin_properties("SamplingProperties"))
    {
        property("Jitter Strength");
        changed |= edit_percentage("##JitterStrength", settings.jitter_strength);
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
    return changed;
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
    ImGui::TextUnformatted("Base Accumulation Weights");
    draw_split_bar("##AccumulationWeights", blend_factor, ImGui::GetFrameHeight() * 0.5f,
                   omega_editor::visualization_colors::u32(current_sample_color),
                   omega_editor::visualization_colors::u32(history_sample_color));
    ImGui::TextColored(current_sample_color, "Current: %.1f%%", blend_factor * 100.0f);
    ImGui::SameLine();
    ImGui::TextColored(history_sample_color, "History: %.1f%%", history_weight * 100.0f);
    ImGui::Spacing();
    ImGui::TextUnformatted("Base Temporal Response");
    const PlotArea plot = begin_plot("##TemporalResponse", 140.0f);
    const auto evaluate = [&](float t)
    {
        return temporal_response(blend_factor, t * float(temporal_preview_frames));
    };
    draw_plot_curve(plot, evaluate, omega_editor::visualization_colors::u32(history_sample_color));
    draw_plot_axes(plot, 0.0f, float(temporal_preview_frames), 0.0f, 1.0f);
    plot.draw->AddLine(plot.point(0.0f, 0.9f), plot.point(1.0f, 0.9f),
                       omega_editor::visualization_colors::u32(reference_color, 0.7f));

    if (plot.hovered)
    {
        const float fraction = plot.mouse_fraction();
        const float frames = std::round(fraction * float(temporal_preview_frames));
        const float response = temporal_response(blend_factor, frames);
        draw_plot_cursor(plot, frames / float(temporal_preview_frames), response,
                         omega_editor::visualization_colors::u32(history_sample_color));
        ImGui::BeginTooltip();
        ImGui::Text("Frames: %.0f", frames);
        ImGui::Text("New lighting: %.2f%%", response * 100.0f);
        ImGui::Text("Old lighting: %.2f%%", (1.0f - response) * 100.0f);
        ImGui::EndTooltip();
    }
    ImGui::TextDisabled("Frames / response to a lighting change");
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("R(n) = 1 - (1 - blend)^n (without history rectification)");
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
        ImGui::SetItemTooltip("Ideal steady-state sample count assuming independent samples, perfect reprojection and "
                              "no history rectification.");
        ImGui::EndTable();
    }
}

bool edit_variance_clipping(omega::VolumetricTemporalSettings& settings)
{
    bool changed = false;
    ImGui::SeparatorText("Variance Clipping");
    ImGui::BeginDisabled(!settings.enabled);
    if (begin_properties("VarianceClippingProperties"))
    {
        property("Enabled");
        changed |= ImGui::Checkbox("##VarianceClippingEnabled", &settings.variance_clipping_enabled);

        ImGui::BeginDisabled(!settings.variance_clipping_enabled);
        property("Tolerance");
        changed |= ImGui::SliderFloat("##VarianceGamma", &settings.variance_gamma, 0.0f, 5.0f, "%.2f sigma",
                                      ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip(
            "Allowed deviation around the current neighborhood mean, in effective standard deviations.");
        property("Absolute Floor");
        changed |= edit_log_float("##AbsoluteUncertainty", settings.absolute_uncertainty, 0.0f, 0.01f, "%.6f");
        ImGui::SetItemTooltip("Minimum uncertainty in scattering units.");
        property("Relative Floor");
        changed |= edit_percentage("##RelativeUncertainty", settings.relative_uncertainty, 0.0f, 0.5f);
        ImGui::SetItemTooltip("Minimum uncertainty relative to the neighborhood mean.");
        ImGui::EndDisabled();
        ImGui::EndTable();
    }
    ImGui::EndDisabled();
    if (settings.enabled && settings.variance_clipping_enabled && settings.blend_factor >= 1.0f)
        ImGui::TextDisabled("Clipping bypassed at a blend factor of 1.");

    return changed;
}

bool edit_volumetric_temporal(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Temporal Accumulation", section_flags))
        return false;

    auto settings = fog.settings().temporal;
    bool changed = false;
    ImGui::SeparatorText("Accumulation");
    if (begin_properties("TemporalProperties"))
    {
        property("Enabled");
        changed |= ImGui::Checkbox("##TemporalEnabled", &settings.enabled);
        ImGui::BeginDisabled(!settings.enabled);
        property("Blend Factor");
        changed |= edit_percentage("##BlendFactor", settings.blend_factor, 0.01f, 1.0f);
        ImGui::SetItemTooltip(
            "Weight of the current jittered sample. Lower values reduce noise but increase temporal lag.");
        ImGui::EndDisabled();
        ImGui::EndTable();
    }
    ImGui::Spacing();
    render_temporal_response(settings);
    ImGui::Spacing();
    changed |= edit_variance_clipping(settings);
    if (changed)
        fog.set_temporal(settings);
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
            ImGui::TextColored(omega_editor::semantic_colors::success, "Valid");
        }
        else
        {
            ImGui::TextColored(omega_editor::semantic_colors::warning, "Invalid");
        }
        ImGui::SetItemTooltip("Whether previous-frame history is available. "
                              "Individual froxels may still reject their history during reprojection.");
        property("Reset History");

        if (omega_editor::widgets::reset_button(
                "##ResetHistory", "Discard accumulated scattering history.\n"
                                  "The next temporal reconstruction pass will use only the current sample."))
        {
            fog.invalidate_history();
        }
        ImGui::SetItemTooltip("Discard accumulated scattering history. The next temporal reconstruction pass will use "
                              "only the current sample.");
        ImGui::EndTable();
    }
    ImGui::TreePop();
    return changed;
}

// Spatial filtering
constexpr uint32_t spatial_kernel_size = 3;
constexpr float spatial_filter_radius = 0.5f;

struct SpatialFilterKernel
{
    std::array<std::array<float, spatial_kernel_size>, 3> weights{};

    float weight(uint32_t x, uint32_t y, uint32_t z) const { return weights[0][x] * weights[1][y] * weights[2][z]; }

    float center_weight() const { return weight(1u, 1u, 1u); }

    float neighbor_weight() const { return 1.0f - center_weight(); }

    float radius(uint32_t axis) const { return weights[axis][0] + weights[axis][2]; }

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
    const ImVec4 heatmap_peak = kernel_color;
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
                const ImVec4 color{std::lerp(background.x, heatmap_peak.x, intensity),
                                   std::lerp(background.y, heatmap_peak.y, intensity),
                                   std::lerp(background.z, heatmap_peak.z, intensity), 1.0f};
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
    const SplitBar bar = draw_split_bar("##SpatialFilterWeights", center_weight, ImGui::GetFrameHeight() * 0.5f,
                                        omega_editor::visualization_colors::u32(kernel_color),
                                        omega_editor::visualization_colors::u32(neighbor_color));
    if (bar.hovered)
    {
        const bool center = bar.first_hovered;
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
        ImGui::TextColored(kernel_color, "%.2f%%", center_weight * 100.0f);
        property("Neighbors");
        ImGui::TextColored(neighbor_color, "%.2f%%", neighbor_weight * 100.0f);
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

bool edit_volumetric_spatial_filter(omega::VolumetricFogFeature& fog)
{
    if (!ImGui::TreeNodeEx("Spatial Filtering", section_flags))
        return false;

    auto settings = fog.settings().spatial_filter;
    bool changed = false;
    if (begin_properties("SpatialFilterProperties"))
    {
        property("Filter Strength");
        changed |= edit_percentage("##SpatialFilterStrength", settings.strength);
        ImGui::SetItemTooltip("Controls the spatial smoothing applied during integration. "
                              "Zero disables filtering; one applies the full kernel on axes with a scale of one.");
        property("Axis Scale");

        VectorEditorOptions axis_options{};

        axis_options.mode = VectorEditorMode::Slider;

        axis_options.min_value = 0.0f;
        axis_options.max_value = 1.0f;

        axis_options.format = "%.2f";

        axis_options.flags = ImGuiSliderFlags_AlwaysClamp;

        axis_options.reset_values = std::array<float, 4>{1.0f, 1.0f, 1.0f, 1.0f};

        changed |= edit_vec3("##SpatialFilterAxisScale", settings.axis_scale, axis_options);

        ImGui::SetItemTooltip("Per-axis spatial filter strength.\n"
                              "X: Horizontal filtering.\n"
                              "Y: Vertical filtering.\n"
                              "Z: Depth filtering.\n"
                              "Lower values preserve detail along the corresponding axis.");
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
    return changed;
}

// Statistics
constexpr uint64_t froxel_texel_size = 8; // RGBA16_FLOAT
constexpr uint64_t raw_scattering_volume_count = 1;
constexpr uint64_t history_volume_count = 2;
constexpr uint64_t integrated_volume_count = 1;
constexpr double bytes_per_mib = 1024.0 * 1024.0;

struct VolumeStatistics
{
    uint64_t column_count = 0;
    uint64_t froxel_count = 0;
    uint64_t volume_size = 0;
    uint64_t raw_size = 0;
    uint64_t history_size = 0;
    uint64_t integration_size = 0;

    uint64_t total_size() const { return raw_size + history_size + integration_size; }
};

VolumeStatistics make_volume_statistics(const omega::VolumetricFogFeature& fog)
{
    const auto& grid = fog.grid_size();
    VolumeStatistics result{};
    result.column_count = uint64_t(grid.width) * grid.height;
    result.froxel_count = result.column_count * grid.depth;
    result.volume_size = result.froxel_count * froxel_texel_size;
    result.raw_size = result.volume_size * raw_scattering_volume_count;
    result.history_size = result.volume_size * history_volume_count;
    result.integration_size = result.volume_size * integrated_volume_count;
    return result;
}

void render_volume_memory(const VolumeStatistics& stats)
{
    const uint64_t total_size = stats.total_size();
    if (total_size == 0)
        return;

    struct Segment
    {
        const char* label;
        uint64_t size;
        uint64_t count;
        ImVec4 color;
    };
    const Segment segments[] = {
        {"Raw", stats.raw_size, raw_scattering_volume_count, current_sample_color},
        {"History", stats.history_size, history_volume_count, history_sample_color},
        {"Integrated", stats.integration_size, integrated_volume_count, integrated_volume_color}};
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float height = ImGui::GetFrameHeight();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 end(origin.x + width, origin.y + height);
    ImGui::InvisibleButton("##VolumeMemory", ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float mouse_x = ImGui::GetMousePos().x;
    float x = origin.x;
    uint64_t cumulative = 0;
    const Segment* hovered_segment = nullptr;
    for (const Segment& segment : segments)
    {
        cumulative += segment.size;
        const float next = origin.x + width * float(double(cumulative) / double(total_size));
        draw->AddRectFilled(ImVec2(x, origin.y), ImVec2(next, end.y), ImGui::GetColorU32(segment.color));
        if (hovered && mouse_x >= x && mouse_x < next)
            hovered_segment = &segment;
        x = next;
    }
    draw->AddRect(origin, end, ImGui::GetColorU32(ImGuiCol_Border));
    if (hovered_segment)
    {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(hovered_segment->label);
        ImGui::Text("%.2f MiB", double(hovered_segment->size) / bytes_per_mib);
        ImGui::Text("%llu texture(s)", static_cast<unsigned long long>(hovered_segment->count));
        ImGui::Text("%.1f%% of volume memory", 100.0 * double(hovered_segment->size) / double(total_size));
        ImGui::EndTooltip();
    }
    for (const Segment& segment : segments)
    {
        if (&segment != &segments[0])
            ImGui::SameLine();
        ImGui::TextColored(segment.color, "%s", segment.label);
    }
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
        property("Raw Scattering");
        ImGui::Text("%.2f MiB", double(stats.raw_size) / bytes_per_mib);
        property("Scattering History");
        ImGui::Text("%.2f MiB", double(stats.history_size) / bytes_per_mib);
        property("Integration");
        ImGui::Text("%.2f MiB", double(stats.integration_size) / bytes_per_mib);
        property("Total");
        ImGui::Text("%.2f MiB", double(stats.total_size()) / bytes_per_mib);
        ImGui::SetItemTooltip(
            "Estimated uncompressed texture payload size. Excludes GPU allocation alignment, padding, "
            "history data buffers and the full-resolution composition output.");
        ImGui::EndTable();
    }
    render_volume_memory(stats);
    ImGui::TreePop();
}

void render_volumetric_overview(const omega::VolumetricFogFeature& fog)
{
    const auto& grid = fog.grid_size();
    const VolumeStatistics stats = make_volume_statistics(fog);
    if (begin_overview("VolumetricOverview"))
    {
        overview_column(0, "Froxel Grid");
        ImGui::Text("%u x %u x %u", grid.width, grid.height, grid.depth);
        overview_column(1, "Volume Memory");
        ImGui::Text("%.2f MiB", double(stats.total_size()) / bytes_per_mib);
        ImGui::EndTable();
    }
}

} // namespace

namespace omega_editor
{

bool edit_volumetric_fog(omega::VolumetricFogFeature& fog)
{
    bool changed = false;
    ImGui::PushID(&fog);

    render_volumetric_overview(fog);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    changed |= edit_froxel_grid(fog);

    ImGui::Spacing();

    changed |= edit_volumetric_medium(fog);

    ImGui::Spacing();

    changed |= edit_volumetric_lighting(fog);

    ImGui::Spacing();

    changed |= edit_volumetric_sampling(fog);

    ImGui::Spacing();

    changed |= edit_volumetric_temporal(fog);

    ImGui::Spacing();

    changed |= edit_volumetric_spatial_filter(fog);

    ImGui::Spacing();

    render_volumetric_statistics(fog);

    ImGui::PopID();
    return changed;
}

} // namespace omega_editor
