#include <omega_shadows_editor/component_editor/editors/directional_shadow_editor.hpp>
#include <omega_shadows_editor/component_editor/editors/shadow_editor.hpp>

#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/plot.hpp>
#include <omega_editor/widgets/integer_editor.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>
#include <omega_editor/widgets/segmented_control.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/ui/visualization_colors.hpp>

#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_shadows/shadows/shadow_cascades.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <vector>

namespace
{

using namespace omega_editor::widgets;

struct CameraDepthRange
{
    float near_depth = 0.1f;
    float far_depth = std::numeric_limits<float>::infinity();
};

struct CascadePreview
{
    omega::ShadowCascadeSettings settings;
    std::vector<omega::ShadowCascade> cascades;
};

bool valid_depth_range(const CameraDepthRange& range, float shadow_distance)
{
    return std::isfinite(range.near_depth) && range.near_depth > 0.0f && !std::isnan(range.far_depth) &&
           std::isfinite(shadow_distance) && std::min(range.far_depth, shadow_distance) > range.near_depth;
}

CascadePreview make_cascade_preview(const omega::ShadowCascadeSettings& settings, uint32_t base_resolution,
                                    const CameraDepthRange& range)
{
    CascadePreview result{settings, {}};
    if (!valid_depth_range(range, settings.max_shadow_distance) || settings.count == 0u)
        return result;

    // The engine validates settings in place. Never mutate the component just to draw a preview
    try
    {
        result.cascades =
            omega::calculate_shadow_cascades(result.settings, base_resolution, range.near_depth, range.far_depth);
    }
    catch (const std::invalid_argument&)
    {
        result.cascades.clear();
    }
    return result;
}

bool reset_manual_splits(omega::ShadowCascadeSettings& settings, uint32_t base_resolution,
                         const CameraDepthRange& range)
{
    auto practical = settings;
    practical.split_mode = omega::CascadeSplitMode::Practical;
    const CascadePreview preview = make_cascade_preview(practical, base_resolution, range);
    if (preview.cascades.size() != settings.count || preview.cascades.empty())
        return false;

    settings.manual_splits.resize(settings.count - 1u);
    for (uint32_t i = 0; i + 1u < settings.count; ++i)
        settings.manual_splits[i] = preview.cascades[i].far_distance;
    return true;
}

struct DepthAxis
{
    float near_depth;
    float far_depth;

    float fraction(float depth) const
    {
        const double n = near_depth;
        const double f = far_depth;
        const double d = std::clamp(double(depth), n, f);
        return float((d - n) / (f - n));
    }

    float depth(float t) const
    {
        const double n = near_depth;
        const double f = far_depth;
        const double p = std::clamp(double(t), 0.0, 1.0);
        return float(std::lerp(n, f, p));
    }
};

ImVec4 cascade_color(uint32_t index)
{
    return omega_editor::visualization_colors::category(index);
}

ImU32 cascade_color_u32(uint32_t index, float opacity = 1.0f)
{
    ImVec4 color = cascade_color(index);
    color.w *= opacity;
    return ImGui::GetColorU32(color);
}

// Both direct manipulation and exact numeric edits use the same strict bounds
bool set_manual_split(omega::ShadowCascadeSettings& settings, uint32_t index, float depth, const DepthAxis& axis)
{
    auto& splits = settings.manual_splits;
    if (index >= splits.size() || !std::isfinite(depth))
        return false;

    const float previous = index == 0u ? axis.near_depth : splits[index - 1u];
    const float next = index + 1u == splits.size() ? axis.far_depth : splits[index + 1u];
    // Use representable float neighbors instead of a fixed world-space epsilon
    const float lower = std::nextafter(previous, next);
    const float upper = std::nextafter(next, previous);
    if (!(previous < lower && lower <= upper && upper < next))
        return false;

    const float split = std::clamp(depth, lower, upper);
    if (split == splits[index])
        return false;
    splits[index] = split;
    return true;
}

void draw_depth_axis(const PlotArea& plot)
{
    const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    for (uint32_t i = 1u; i < 4u; ++i)
    {
        const float t = float(i) / 4.0f;
        plot.draw->AddLine(plot.point(t, 0.0f), plot.point(t, 1.0f), ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.18f));
    }

    const char* labels[] = {"Near", "Far"};
    for (uint32_t i = 0u; i < 2u; ++i)
    {
        const ImVec2 p = plot.point(float(i), 0.0f);
        const ImVec2 size = ImGui::CalcTextSize(labels[i]);
        const float x = i == 0u ? p.x : p.x - size.x;
        plot.draw->AddText(ImVec2(x, p.y + 4.0f), color, labels[i]);
    }
}

bool render_cascade_ranges(omega::ShadowCascadeSettings& settings, CascadePreview& preview, uint32_t base_resolution,
                           const CameraDepthRange& range, const DepthAxis& axis, bool editable)
{
    ImGui::TextUnformatted("Cascade Coverage");
    const float row_height = ImGui::GetTextLineHeightWithSpacing() * 2.0f + 12.0f;
    const float count = float(preview.cascades.size());
    const PlotArea plot = begin_plot("##CascadeCoverage", row_height * count + ImGui::GetFontSize() + 16.0f, false);
    const bool item_active = ImGui::IsItemActive();
    const bool item_clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    const float row = plot.height() / count;
    const ImVec2 mouse = ImGui::GetMousePos();
    const float handle_radius = std::max(5.0f, ImGui::GetFontSize() * 0.4f);
    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID drag_id = ImGui::GetID("CascadeDragIndex");
    const ImGuiID offset_id = ImGui::GetID("CascadeDragOffset");
    int selected = storage->GetInt(drag_id, -1);
    int hovered_handle = -1;

    if (editable && plot.hovered)
    {
        const int i = std::clamp(int((mouse.y - plot.min.y) / row), 0, int(count) - 1);
        if (i + 1 < int(count))
        {
            const float x = plot.point(axis.fraction(preview.cascades[i].far_distance), 0.0f).x;
            if (std::abs(mouse.x - x) <= handle_radius + 3.0f)
                hovered_handle = i;
        }
    }
    if (!editable || !item_active)
        selected = -1;
    if (item_clicked)
    {
        selected = hovered_handle;
        if (selected >= 0)
        {
            const float x = plot.point(axis.fraction(preview.cascades[selected].far_distance), 0.0f).x;
            storage->SetFloat(offset_id, mouse.x - x);
        }
    }

    bool changed = false;
    if (editable && item_active && selected >= 0 && selected + 1 < int(count) &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f))
    {
        const float t = (mouse.x - storage->GetFloat(offset_id, 0.0f) - plot.min.x) / plot.width();
        changed = set_manual_split(settings, uint32_t(selected), axis.depth(t), axis);
        if (changed)
            preview = make_cascade_preview(settings, base_resolution, range);
    }
    storage->SetInt(drag_id, selected);
    if (hovered_handle >= 0 || (item_active && selected >= 0))
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

    draw_depth_axis(plot);
    plot.draw->PushClipRect(plot.min, plot.max, true);
    for (uint32_t i = 0; i < preview.cascades.size(); ++i)
    {
        const auto& c = preview.cascades[i];
        const float y = plot.min.y + (float(i) + 0.65f) * row;
        const float half_height = row * 0.22f;
        const float x0 = plot.point(axis.fraction(c.near_distance), 0.0f).x;
        const float x1 = plot.point(axis.fraction(c.far_distance), 0.0f).x;
        const float x2 = plot.point(axis.fraction(c.render_far_distance), 0.0f).x;
        const ImU32 color = cascade_color_u32(i);
        plot.draw->AddRectFilled(ImVec2(x0, y - half_height), ImVec2(x1, y + half_height), cascade_color_u32(i, 0.85f),
                                 2.0f);
        if (x2 > x1)
        {
            plot.draw->AddRectFilled(ImVec2(x1, y - half_height), ImVec2(x2, y + half_height),
                                     cascade_color_u32(i, 0.25f));
            plot.draw->AddRect(ImVec2(x1, y - half_height), ImVec2(x2, y + half_height), color);
        }
        if (i + 1u < preview.cascades.size())
        {
            plot.draw->AddLine(ImVec2(x1, y - half_height - 2.0f), ImVec2(x1, y + half_height + 2.0f),
                               ImGui::GetColorU32(ImGuiCol_Text), 1.0f);
            // Display the split as a normalized depth fraction above its handle
            char split_label[24]{};
            std::snprintf(split_label, sizeof(split_label), "%.4g", axis.fraction(c.far_distance));
            const ImVec2 label_size = ImGui::CalcTextSize(split_label);
            const float label_x =
                std::clamp(x1 - label_size.x * 0.5f, plot.min.x, std::max(plot.min.x, plot.max.x - label_size.x));
            plot.draw->AddText(ImVec2(label_x, y - half_height - label_size.y - 3.0f),
                               ImGui::GetColorU32(ImGuiCol_Text), split_label);
            if (editable)
            {
                const bool active = int(i) == selected || int(i) == hovered_handle;
                plot.draw->AddCircleFilled(ImVec2(x1, y), active ? handle_radius + 1.0f : handle_radius,
                                           ImGui::GetColorU32(active ? ImGuiCol_Text : ImGuiCol_SliderGrabActive));
                plot.draw->AddCircle(ImVec2(x1, y), handle_radius, ImGui::GetColorU32(ImGuiCol_FrameBg), 16, 1.5f);
            }
        }
    }
    plot.draw->PopClipRect();

    for (uint32_t i = 0; i < preview.cascades.size(); ++i)
    {
        char label[24]{};
        std::snprintf(label, sizeof(label), "C%u", i);
        const ImVec2 size = ImGui::CalcTextSize(label);
        const float y = plot.min.y + (float(i) + 0.65f) * row;
        plot.draw->AddText(ImVec2(plot.min.x - size.x - 6.0f, y - size.y * 0.5f), cascade_color_u32(i), label);
    }
    if (plot.hovered || (item_active && selected >= 0))
    {
        const int i = selected >= 0 ? selected : std::clamp(int((mouse.y - plot.min.y) / row), 0, int(count) - 1);
        if (i >= 0 && i < int(preview.cascades.size()))
        {
            const auto& c = preview.cascades[i];
            ImGui::BeginTooltip();
            ImGui::Text("Cascade %d", i);
            ImGui::Text("Logical: %.4g - %.4g", axis.fraction(c.near_distance), axis.fraction(c.far_distance));
            ImGui::Text("Rendered: %.4g - %.4g", axis.fraction(c.near_distance), axis.fraction(c.render_far_distance));
            ImGui::Text("Outgoing overlap: %.4g", axis.fraction(c.render_far_distance) - axis.fraction(c.far_distance));
            ImGui::Text("Requested resolution: %u x %u", c.resolution, c.resolution);
            if (editable && i + 1 < int(count))
                ImGui::TextDisabled("Drag the handle to change the split fraction.");
            ImGui::EndTooltip();
        }
    }
    ImGui::TextDisabled("Solid: logical range   Tinted: blend overlap");
    if (editable)
        ImGui::TextDisabled("Drag a split handle horizontally to edit its fraction.");
    return changed;
}

float cascade_weight(const std::vector<omega::ShadowCascade>& cascades, uint32_t i, float depth)
{
    const auto& c = cascades[i];
    if (depth < c.near_distance || depth > c.render_far_distance)
        return 0.0f;

    if (i > 0u)
    {
        const float incoming_end = cascades[i - 1u].render_far_distance;
        if (incoming_end > c.near_distance && depth < incoming_end)
            return std::clamp((depth - c.near_distance) / (incoming_end - c.near_distance), 0.0f, 1.0f);
    }
    if (i + 1u < cascades.size() && depth >= c.far_distance)
    {
        const float width = c.render_far_distance - c.far_distance;
        return width > 0.0f ? std::clamp((c.render_far_distance - depth) / width, 0.0f, 1.0f) : 0.0f;
    }
    return 1.0f;
}

void render_cascade_blending(const CascadePreview& preview, const DepthAxis& axis)
{
    ImGui::TextUnformatted("Cascade Blend Weights");
    const PlotArea plot = begin_plot("##CascadeBlending", 140.0f, false);
    draw_depth_axis(plot);
    const ImU32 grid = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.2f);
    plot.draw->AddLine(plot.point(0.0f, 0.5f), plot.point(1.0f, 0.5f), grid);
    const ImU32 label_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    for (float weight : {0.0f, 0.5f, 1.0f})
    {
        const char* label = weight == 0.0f ? "0" : weight == 0.5f ? "0.5" : "1";
        const ImVec2 size = ImGui::CalcTextSize(label);
        const ImVec2 p = plot.point(0.0f, weight);
        plot.draw->AddText(ImVec2(p.x - size.x - 6.0f, p.y - size.y * 0.5f), label_color, label);
    }

    // A linear depth axis makes the blend ramps straight lines
    const auto draw_segment = [&](float a, float b, float wa, float wb, ImU32 color)
    {
        if (b < a)
            return;
        plot.draw->AddLine(plot.point(axis.fraction(a), wa), plot.point(axis.fraction(b), wb), color, 2.0f);
    };
    plot.draw->PushClipRect(plot.min, plot.max, true);
    for (uint32_t i = 0; i < preview.cascades.size(); ++i)
    {
        const auto& c = preview.cascades[i];
        const float incoming_end = i > 0u ? preview.cascades[i - 1u].render_far_distance : c.near_distance;
        const ImU32 color = cascade_color_u32(i);
        draw_segment(c.near_distance, incoming_end, 0.0f, 1.0f, color);
        draw_segment(incoming_end, c.far_distance, 1.0f, 1.0f, color);
        draw_segment(c.far_distance, c.render_far_distance, 1.0f, 0.0f, color);
    }
    if (plot.hovered)
    {
        const float t = plot.mouse_fraction();
        const float depth = axis.depth(t);
        plot.draw->AddLine(plot.point(t, 0.0f), plot.point(t, 1.0f), label_color);
        ImGui::BeginTooltip();
        ImGui::Text("Depth fraction: %.4g", t);
        for (uint32_t i = 0; i < preview.cascades.size(); ++i)
        {
            const float weight = cascade_weight(preview.cascades, i, depth);
            if (weight > 0.0f)
            {
                ImGui::TextColored(cascade_color(i), "C%u: %.1f%%", i, weight * 100.0f);
                plot.draw->AddCircleFilled(plot.point(t, weight), 3.0f, cascade_color_u32(i));
            }
        }
        ImGui::EndTooltip();
    }
    plot.draw->PopClipRect();
    ImGui::TextDisabled("Normalized depth / visibility contribution");
}

bool render_cascade_table(omega::ShadowCascadeSettings& settings, const CascadePreview& preview, const DepthAxis& axis,
                          bool editable)
{
    bool changed = false;
    if (!ImGui::TreeNodeEx("Cascade Details", section_flags))
        return false;

    if (ImGui::BeginTable("CascadeDetails", 5,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchSame |
                              ImGuiTableFlags_NoSavedSettings))
    {
        ImGui::TableSetupColumn("Cascade");
        ImGui::TableSetupColumn("Near");
        ImGui::TableSetupColumn("Far / Split");
        ImGui::TableSetupColumn("Render Far");
        ImGui::TableSetupColumn("Resolution");
        ImGui::TableHeadersRow();
        for (uint32_t i = 0; i < preview.cascades.size(); ++i)
        {
            const auto& c = preview.cascades[i];
            ImGui::PushID(int(i));
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(cascade_color(i), "C%u", i);
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%.4g", axis.fraction(c.near_distance));
            ImGui::TableSetColumnIndex(2);
            if (editable && i + 1u < preview.cascades.size())
            {
                float split = axis.fraction(settings.manual_splits[i]);
                ImGui::SetNextItemWidth(-1.0f);
                if (ImGui::DragFloat("##Split", &split, 0.001f, 0.0f, 1.0f, "%.4g", ImGuiSliderFlags_AlwaysClamp))
                    changed |= set_manual_split(settings, i, axis.depth(split), axis);
            }
            else
                ImGui::Text("%.4g", axis.fraction(c.far_distance));
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%.4g", axis.fraction(c.render_far_distance));
            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%u", c.resolution);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::TextDisabled("Depth values are normalized to the Near-Far range.");
    ImGui::TreePop();
    return changed;
}

bool edit_shadow_cascades(omega::ShadowCascadeSettings& cascades, uint32_t base_resolution,
                          const CameraDepthRange* camera_range)
{
    if (!ImGui::TreeNodeEx("Cascades", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
        return false;

    const CameraDepthRange range = camera_range ? *camera_range : CameraDepthRange{};
    auto settings = cascades;
    bool changed = false;
    bool topology_changed = false;
    ImGui::Spacing();
    ImGui::SeparatorText("Configuration");
    if (begin_properties("CascadeProperties"))
    {
        property("Cascade Count");
        uint32_t count = settings.count;

        if (edit_count("##Count", count, 1u, std::max(16u, settings.count), 1u, 4u))
        {
            topology_changed = count != settings.count;

            changed |= topology_changed;

            settings.count = count;
        }

        property("Resolution Scale");
        changed |= edit_percentage("##ResolutionScale", settings.resolution_scale, 0.01f, 1.0f);

        ImGui::SetItemTooltip("Cascade i requests base resolution * scale^i.");
        property("Max Shadow Distance");
        changed |= ImGui::DragFloat("##ShadowDistance", &settings.max_shadow_distance, 1.0f, 0.01f, 10000.0f, "%.2f",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Effective shadow far depth is limited by the camera far plane.");
        property("Max Occluder Distance");
        changed |= ImGui::DragFloat("##OccluderDistance", &settings.max_occluder_distance, 1.0f, 0.0f, 10000.0f, "%.2f",
                                    ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Extends the light-space near plane to include potential off-screen casters.");
        property("Split Mode");
        constexpr const char* modes[] = {"Practical", "Manual"};
        int mode = settings.split_mode == omega::CascadeSplitMode::Manual ? 1 : 0;
        if (edit_segmented("##SplitMode", mode, modes))
        {
            settings.split_mode = mode == 0 ? omega::CascadeSplitMode::Practical : omega::CascadeSplitMode::Manual;
            topology_changed = true;
            changed = true;
        }
        if (settings.split_mode == omega::CascadeSplitMode::Practical)
        {
            property("Split Lambda");
            changed |= edit_factor("##Lambda", settings.split_lambda, 0.0f, 1.0f, "Linear", "Logarithmic");
            ImGui::SetItemTooltip("0 = linear, 1 = logarithmic, 0.5 = equal combination.");
        }
        property("Blend Fraction");
        changed |= edit_percentage("##Blend", settings.blend_fraction);
        ImGui::SetItemTooltip(
            "Each cascade extends into the following cascade by this fraction of its logical interval.");
        ImGui::EndTable();
    }

    bool manual = settings.split_mode == omega::CascadeSplitMode::Manual;
    if (manual && topology_changed && !reset_manual_splits(settings, base_resolution, range))
    {
        // Do not commit an unusable topology when the preview range cannot contain the new splits
        settings.count = cascades.count;
        settings.split_mode = cascades.split_mode;
        settings.manual_splits = cascades.manual_splits;
        manual = settings.split_mode == omega::CascadeSplitMode::Manual;
        ImGui::TextDisabled("Cannot initialize manual splits for this camera range.");
    }

    // Repair manual boundaries only when a real max-distance edit requires it, never on a preview-only change
    CascadePreview preview = make_cascade_preview(settings, base_resolution, range);
    if (manual && settings.max_shadow_distance != cascades.max_shadow_distance && !preview.cascades.empty() &&
        (settings.manual_splits != preview.settings.manual_splits || settings.count != preview.settings.count))
    {
        // Redistribute using the practical scheme rather than compressing invalid splits against each other
        if (reset_manual_splits(settings, base_resolution, range))
            preview = make_cascade_preview(settings, base_resolution, range);
    }
    if (manual && settings.max_shadow_distance != cascades.max_shadow_distance && preview.cascades.empty())
    {
        settings.max_shadow_distance = cascades.max_shadow_distance;
        preview = make_cascade_preview(settings, base_resolution, range);
        ImGui::TextDisabled("Shadow distance edit rejected: no valid cascade preview.");
    }
    ImGui::Spacing();
    ImGui::SeparatorText("Distribution");
    if (manual)
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Practical Splits");

        ImGui::BeginDisabled(!valid_depth_range(range, settings.max_shadow_distance));

        if (omega_editor::widgets::reset_button_right("##ResetPracticalSplits",
                                                      "Initialize manual splits using the current practical lambda "
                                                      "and depth range."))
        {
            if (reset_manual_splits(settings, base_resolution, range))
            {
                changed = true;
                preview = make_cascade_preview(settings, base_resolution, range);
            }
        }

        ImGui::EndDisabled();
    }

    if (preview.cascades.empty())
    {
        ImGui::TextDisabled("No valid cascade preview. Check the camera range and cascade count.");
    }
    else
    {
        bool editable = manual && settings.count == preview.settings.count &&
                        settings.manual_splits == preview.settings.manual_splits;
        if (manual && !editable)
        {
            ImGui::TextWrapped(
                "Stored manual splits do not match this camera range. Showing the engine's corrected preview.");
            if (ImGui::Button("Apply Corrected Splits"))
            {
                settings.count = preview.settings.count;
                settings.manual_splits = preview.settings.manual_splits;
                changed = true;
                editable = true;
            }
        }
        const DepthAxis axis{preview.cascades.front().near_distance, preview.cascades.back().far_distance};
        changed |= render_cascade_ranges(settings, preview, base_resolution, range, axis, editable);
        ImGui::Spacing();
        render_cascade_blending(preview, axis);
        ImGui::Spacing();
        changed |= render_cascade_table(settings, preview, axis, editable);
    }
    if (changed)
        cascades = settings;
    ImGui::TreePop();
    return changed;
}

bool edit_directional_shadow_impl(omega::DirectionalShadow& shadow, const CameraDepthRange* camera_range)
{
    ImGui::PushID(&shadow);
    bool changed = omega_editor::edit_shadow(shadow, 256, 4096);
    changed |= edit_shadow_cascades(shadow.cascades, shadow.map.resolution, camera_range);
    ImGui::PopID();
    return changed;
}

} // namespace

namespace omega_editor
{

bool edit_directional_shadow(omega::DirectionalShadow& shadow)
{
    return edit_directional_shadow_impl(shadow, nullptr);
}

} // namespace omega_editor
